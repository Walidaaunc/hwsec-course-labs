#include"util.h"
// mman library to be used for hugepage allocations (e.g. mmap or posix_memalign only)
#include <sys/mman.h>

// TODO: define your own buffer size
#define BUFF_SIZE (1<<21)
#define CACHE_LINE_SIZE 64
#define NUM_BITS 8
#define L2_SIZE 1048576
#define L2_ASSOCIATIVITY 16
#define L2_NUM_OF_SETS  (L2_SIZE / (L2_ASSOCIATIVITY * CACHE_LINE_SIZE))

int main(int argc, char **argv)
{
  // Allocate a buffer using huge page
  // See the handout for details about hugepage management
  void *buf= mmap(NULL, BUFF_SIZE, PROT_READ | PROT_WRITE, MAP_POPULATE |
  	                MAP_ANONYMOUS | MAP_PRIVATE | MAP_HUGETLB, -1, 0);

  if (buf == (void*) - 1) {
    perror("mmap() error\n");
    exit(EXIT_FAILURE);
  }

  // The first access to a page triggers overhead associated with
  // page allocation, TLB insertion, etc.
  // Thus, we use a dummy write here to trigger page allocation
  // so later access will not suffer from such overhead.

  *((char *)buf) = 1; // dummy write to trigger page allocation

  // TODO:
  // Put your covert channel setup code here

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

  printf("Please type a message.\n");

  bool sending = true;
  while (sending) {
    char text_buf[128];
    fgets(text_buf, sizeof(text_buf), stdin);

    // TODO:
    // Put your covert channel code here
    int secret_value = (int) string_to_int(text_buf);
    if (secret_value < 0 || secret_value > 255) {
        printf("Please provide a value within the range 0-255\n");
        continue;
    }

    volatile uint8_t tmp;
    for (int step = 0; step < 200000; step++) {
        // Set 0 is always evicted whenever the sender transmits a valid value
        for (int way = 0; way < L2_ASSOCIATIVITY; way++) {
            tmp = *eviction_sets[0][way];
        }

        // For sets 1-8, each is accessed only if its corresponding bit is 1
        for (int i = 0; i < NUM_BITS; i++) {
            if ((secret_value >> i) & 1) {
                int target_set = i + 1;
                for (int way = 0; way < L2_ASSOCIATIVITY; way++) {
                    tmp = *eviction_sets[target_set][way];
                }
            }
        }
    }

    printf("Value %d sent\n", secret_value);
    for (volatile int delay = 0; delay < 100000; delay++);
  }

  munmap(buf, BUFF_SIZE);
  printf("Sender finished.\n");
  return 0;
}