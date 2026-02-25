
#include"util.h"
// mman library to be used for hugepage allocations (e.g. mmap or posix_memalign only)
#include <sys/mman.h>

#define BUFF_SIZE (1<<21)
#define CACHE_LINE_SIZE 64
#define NUM_BITS 8
#define L2_SIZE 1048576
#define L2_ASSOCIATIVITY 16
#define L2_NUM_OF_SETS  (L2_SIZE / (L2_ASSOCIATIVITY * CACHE_LINE_SIZE))
#define L2_L3_THRESHOLD 120     // (Threshold from 1.5.txt) + 2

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

    uint8_t target_set_indices[NUM_BITS] = {0, 1, 2, 3, 4, 5, 6, 7};
    volatile uint8_t *eviction_sets[NUM_BITS][L2_ASSOCIATIVITY];
    uintptr_t base_address = (uintptr_t) buf;

    for (int set = 0; set < NUM_BITS; set++) {
        for (int way = 0; way < L2_ASSOCIATIVITY; way++) {
            // Offsets by (Set Index * 64) to select the correct set
            // Multiplies (Way * 64 * 1024) as a stride to wrap around within that set
            uintptr_t offset = target_set_indices[set] * CACHE_LINE_SIZE + way * CACHE_LINE_SIZE * L2_NUM_OF_SETS;
            eviction_sets[set][way] = (volatile uint8_t *) (base_address + offset);
        }
    }

    char old_secret_value[NUM_BITS] = {'0', '0', '0', '0', '0', '0', '0', '0'};
    char new_secret_value[NUM_BITS] = {'0', '0', '0', '0', '0', '0', '0', '0'};
    int stable_count = 0;

	printf("Please press enter.\n");

	char text_buf[2];
	fgets(text_buf, sizeof(text_buf), stdin);

	printf("Receiver now listening.\n");

	bool listening = true;
	while (listening) {
		// Put your covert channel code here

		// Primes the eviction sets
        for (int set = 0; set < NUM_BITS; set++) {
          for (int way = 0; way < L2_ASSOCIATIVITY; way++) {
                volatile uint8_t tmp = *eviction_sets[set][way];
          }
        }

        // Introduces an approximate delay of 10,000 clock cycles
        // (as noted by the Professor in Lecture 4, empirically chosen for timing measurements)
        for (volatile int delay = 0; delay < 10000; delay++);

        // Probes the eviction sets
        for (int set = 0; set < NUM_BITS; set++) {
          int has_changed = 0;
          int slow_fetch = 0;

          for (int way = L2_ASSOCIATIVITY - 1; way >= 0; way--) {
                uint64_t measured_time = measure_one_block_access_time((uint64_t)eviction_sets[set][way]);
                if (measured_time >= L2_L3_THRESHOLD) {
                    slow_fetch++;
                }
          }

          // Applies a simple majority rule: if more than 50% of the lines were evicted,
          // it is likely that the sender transmitted a '1'
          if (slow_fetch > L2_ASSOCIATIVITY / 2) {
            has_changed = 1;
          }

          new_secret_value[NUM_BITS - 1 - set] = has_changed ? '1' : '0';
        }

        if (strncmp(new_secret_value, old_secret_value, NUM_BITS) != 0) {
            stable_count++;
            if (stable_count > 50) {    // Ensures that the value stabilizes
                long current_value = strtol(new_secret_value, NULL, 2);
                if (current_value != 0) {
                    printf("%ld\n", strtol(new_secret_value, NULL, 2));
                    fflush(stdout);
                }

                memcpy(old_secret_value, new_secret_value, NUM_BITS);
                stable_count = 0;
            }
        } else {    //  Radio silence (i.e., no activity detected) indicates no change
            stable_count = 0;
        }
	}

    munmap(buf, BUFF_SIZE);
	printf("Receiver finished.\n");
	return 0;
}


