#include"util.h"
// mman library to be used for hugepage allocations (e.g. mmap or posix_memalign only)
#include <sys/mman.h>

#define BUFF_SIZE (1<<21)
#define CACHE_LINE_SIZE 64
#define NUM_BITS 8
#define L2_SIZE 1048576
#define L2_ASSOCIATIVITY 16
#define L2_NUM_OF_SETS  (L2_SIZE / (L2_ASSOCIATIVITY * CACHE_LINE_SIZE))
#define L2_L3_THRESHOLD 120     // 118 (Threshold from 1.5.txt) + 2

// Iterates through the frequency array to find which value has the highest count
int mode(int frequency[], int length) {
    int max_count = 0;
    int most_occurring_value = 0;

    for (int i = 0; i < length; i++) {
        if (frequency[i] > max_count) {
            max_count = frequency[i];
            most_occurring_value = i;
        }
    }

    return most_occurring_value;
}

int main(int argc, char **argv)
{
	// Put your covert channel setup code here
	void *buf= mmap(NULL, BUFF_SIZE, PROT_READ | PROT_WRITE, MAP_POPULATE |
	                MAP_ANONYMOUS | MAP_PRIVATE | MAP_HUGETLB, -1, 0);

    if (buf == (void*) - 1) {
        perror("mmap() error\n");
        exit(EXIT_FAILURE);
    }

    *((char *)buf) = 1; // dummy write to trigger page allocation

    // Set 0 is utilized to indicate active data transmission
    // Sets 1–8 represent values from 0 to 255, with each bit assigned to a separate set
    uint8_t target_set_indices[NUM_BITS + 1] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    volatile uint8_t *eviction_sets[NUM_BITS + 1][L2_ASSOCIATIVITY];
    uintptr_t base_address = (uintptr_t) buf;

    // Builds 9 eviction sets, one per set (16-way associative, matching the L2 cache architecture)
    for (int set = 0; set < NUM_BITS + 1; set++) {
        for (int way = 0; way < L2_ASSOCIATIVITY; way++) {
            // Offsets by (Set Index * 64) to select the correct set
            // Multiplies (Way * 64 * 1024) as a stride to wrap around within that set
            uintptr_t offset = target_set_indices[set] * CACHE_LINE_SIZE + way * CACHE_LINE_SIZE * L2_NUM_OF_SETS;
            eviction_sets[set][way] = (volatile uint8_t *) (base_address + offset);
        }
    }

    char current_secret_value[NUM_BITS + 1] = {'0', '0', '0', '0', '0', '0', '0', '0'};
    current_secret_value[NUM_BITS] = '\0';

    // stable_count and silence_count are used to promote synchronization
    int stable_count = 0;   // stable_count is used to stabilize the inferred value and avoid unnecessary prints
    int silence_count = 0;  // silence_count prevents the receiver from printing during the sender's idle periods

    // valid_value is set to true whenever the sender is transmitting (indicated by eviction of set 0)
    bool valid_value = false;

    // already_printed is initially set to true to ignore any garbage values before the sender begins transmission
    // Additionally, already_printed prevents duplicate printing of received values
    bool already_printed = true;

    // Stores the frequency of each inferred value within a 500-sample window to reduce noise
    // by selecting the most frequent value
    int frequency[256];
    memset(frequency, 0, sizeof(frequency));

	printf("Please press enter.\n");

	char text_buf[2];
	fgets(text_buf, sizeof(text_buf), stdin);

	printf("Receiver now listening.\n");

	bool listening = true;
	while (listening) {
	    // Put your covert channel code here

		// Primes the eviction sets
        for (int set = 0; set < NUM_BITS + 1; set++) {
            for (int way = 0; way < L2_ASSOCIATIVITY; way++) {
                volatile uint8_t tmp = *eviction_sets[set][way];
            }
        }

        // Introduces an approximate delay of 10,000 clock cycles
        // (as noted by the Professor in Lecture 4, empirically chosen for timing measurements)
        for (volatile int delay = 0; delay < 10000; delay++);

        // Probes the eviction sets
        for (int set = 0; set < NUM_BITS + 1; set++) {
            int has_changed = 0;    // Tracks whether the receiver has set a bit to 1 by evicting the corresponding set
            int slow_fetch = 0;     // Calculates the number of cache lines with slow read times, indicating evictions

            // Probes in reverse order to minimize cache thrashing
            for (int way = L2_ASSOCIATIVITY - 1; way >= 0; way--) {
                uint64_t measured_time = measure_one_block_access_time((uint64_t)eviction_sets[set][way]);
                if (measured_time >= L2_L3_THRESHOLD) {
                    slow_fetch++;
                }
            }

            // Applies a simple majority rule: if more than 50% of the lines were evicted,
            // it is likely that the sender transmitted a 1
            if (slow_fetch > L2_ASSOCIATIVITY / 2) {
                has_changed = 1;
            }

            if (set == 0) {
                valid_value = has_changed;
            } else {
                current_secret_value[NUM_BITS - set] = has_changed ? '1' : '0';
            }
        }

        if (valid_value) {
            stable_count++;
            int index = strtol(current_secret_value, NULL, 2);
            frequency[index]++;

            // Ensures that the value stabilizes
            if (stable_count > 400 && !already_printed) {
                int current_value = mode(frequency, 256);
                if (frequency[current_value] > 0) {
                    printf("%d\n", current_value);
                    fflush(stdout);
                    already_printed = true;
                }

                memset(frequency, 0, sizeof(frequency));
                stable_count = 0;
            }
        } else {    //  Radio silence (i.e., no activity detected) indicates no change
            silence_count++;
            // Ensures a clean state reset by requiring a sustained low signal before allowing
            // the next value to be processed
            if (silence_count > 1500) {
                stable_count = 0;
                memset(frequency, 0, sizeof(frequency));
                already_printed = false;
                silence_count = 0;
            }
        }
	}

    munmap(buf, BUFF_SIZE);
	printf("Receiver finished.\n");
	return 0;
}