#include <emmintrin.h>

#include "shared.hh"
#include "params.hh"
#include "util.hh"

// Physical Page Number to Virtual Page Number Map
std::map<uint64_t, uint64_t> PPN_VPN_map;

// Base pointer to a large memory pool
void * allocated_mem;

/*
 * setup_PPN_VPN_map
 *
 * Populates the Physical Page Number -> Virtual Page Number mapping table
 *
 * Inputs: mem_map - Base pointer to the large allocated pool
 *         PPN_VPN_map - Reference to a PPN->VPN map 
 *
 * Side-Effects: For *each page* in the allocated pool, the virtual page 
 *               number is into the map with a key corresponding to the 
 *               page's physical page number.
 *
 */
void setup_PPN_VPN_map(void * mem_map,
                       std::map<uint64_t, uint64_t> &PPN_VPN_map) {
    // TODO: Exercise 1-3
    uint64_t base_address = (uint64_t) mem_map; // Base address of the reverse page table (mem_map)
    uint64_t reverse_page_table_size = 2ULL * 1024 * 1024 * 1024;  // Reverse page table spans a 2 GB region

    // Iterates over 2 MB virtual pages
    for (uint64_t offset = 0; offset < reverse_page_table_size; offset += HUGE_PAGE_SIZE) {
        uint64_t virtual_address = base_address + offset;
        uint64_t physical_address = virt_to_phys(virtual_address);

        // Uses 2 MB page granularity: dropping the lower 21 bits
        // to map physical frame number (PFN) to virtual page number (VPN)
        PPN_VPN_map[physical_address >> 21] = virtual_address >> 21;
    }
}

/*
 * allocate_pages
 *
 * Allocates a memory block of size BUFFER_SIZE_MB
 *
 * Make sure to write something to each page in the block to ensure
 * that the memory has actually been allocated!
 *
 * Inputs: none
 * Outputs: A pointer to the beginning of the allocated memory block
 */
void * allocate_pages(uint64_t memory_size) {
    void * memory_block = mmap(NULL, memory_size, PROT_READ | PROT_WRITE,
            MAP_POPULATE | MAP_ANONYMOUS | MAP_PRIVATE | MAP_HUGETLB, -1, 0);
    assert(memory_block != (void*)-1);

    for (uint64_t i = 0; i < memory_size; i += HUGE_PAGE_SIZE) {
        uint64_t * addr = (uint64_t *) ((uint8_t *) (memory_block) + i);
        *addr = i;
    } 

    return memory_block;
}

/* 
 * virt_to_phys
 *
 * Determines the physical address mapped to by a given virtual address
 *
 * Inputs: virt_addr - A virtual pointer/address
 * Output: phys_ptr - The physical address corresponding to the virtual pointer
 *                    IMPORTANT: If the virtual pointer is not currently
 *                               present, return 0
 *
 */


uint64_t virt_to_phys(uint64_t virt_addr) {
    uint64_t phys_addr = 0;

    FILE * pagemap;
    uint64_t entry;

    // TODO: Exercise 1-1
    // Compute the virtual page number from the virtual address
    uint64_t virt_page_number = virt_addr / 0x1000;
    uint64_t file_offset = virt_page_number * sizeof(uint64_t);

    if ((pagemap = fopen("/proc/self/pagemap", "r"))) {
        if (lseek(fileno(pagemap), file_offset, SEEK_SET) == file_offset) {
            if (fread(&entry, sizeof(uint64_t), 1, pagemap)) {
                if (entry & (1ULL << 63)) { // Bit 63 indicates whether the page is present in memory
                    uint64_t phys_page_number = entry & ((1ULL << 54) - 1); // Extracts bits 0-53 from the entry
                    // TODO: Exercise 1-1
                    // Using the extracted physical page number,
                    // derive the physical address

                    // Each page is 4 KB, so shifting the page number left by 12 bits computes
                    // the base physical address
                    uint64_t base_address = phys_page_number << 12;

                    // Extracts the page offset (lower 12 bits) from the virtual address
                    uint64_t page_offset = virt_addr & 0xFFF;

                    // Constructs the physical address by adding the page offset to the base address
                    phys_addr = base_address + page_offset;
                }
            }
        }
        fclose(pagemap);
    }
    return phys_addr;
}

/*
 * phys_to_virt
 *
 * Determines the virtual address mapping to a given physical address
 *
 * HINT: This should use your PPN_VPN_map!
 *
 * Inputs: phys_addr - A physical pointer/address
 * Output: virt_addr - The virtual address corresponding to the physical pointer
 *                     If the physical pointer is not mapped, return 0
 *
 */

uint64_t phys_to_virt(uint64_t phys_addr) {
    // TODO: Exercise 1-4

    // Extracts the physical frame number (PFN) from the physical address
    // by removing the 21-bit offset within the 2 MB page
    uint64_t physical_frame_number = phys_addr >> 21;

    uint64_t offset = phys_addr & 0x1FFFFF; // Extract the offset within the 2 MB page (lower 21 bits)

    // Attempts a reverse lookup: physical frame -> virtual page
    auto it = PPN_VPN_map.find(physical_frame_number);
    if (it == PPN_VPN_map.end()) {
        return 0;   // No reverse mapping exists
    }

    uint64_t virtual_page_number = it->second;  // The VPN is the second element in the pair

    // Combines the virtual page number with the offset within the 2 MB page
    // by shifting the VPN left by 21 bits and adding the 21-bit page offset.
    // According to the assignment write-up, the lower 12 bits (representing the 4 KB offset)
    // remain unchanged. The upper 9 bits of the 2 MB offset are effectively treated as part
    // of the page number when working at the 2 MB page granularity and do not require translation.
    return (virtual_page_number << 21) + offset;
}


/*
 * get_rand_addr
 *
 * Gets a random virtual address (aligned to cacheline size)
 *
 *
 * Inputs: allocate buffer size 
 * Output: virt_addr - A random virtual address within the allocated memory
 *
 */

char* get_rand_addr(size_t buf_size)
{
    size_t num_cls = buf_size / CACHELINE_SIZE;
    size_t idx = rand64() % num_cls;
    return (char*)allocated_mem + idx * CACHELINE_SIZE;
}

/*
 * measure_bank_latency
 *
 * Measures a (potential) bank collision between two addresses,
 * and returns its timing characteristics.
 *
 * Inputs: addr_A/addr_B - Two (virtual) addresses used to observe
 *                         potential contention
 * Output: Timing difference (derived by a scheme of your choice)
 *
 */
uint64_t measure_bank_latency(volatile char *addr_A, volatile char *addr_B) {
    // TODO: Exercise 2-2

    uint64_t start, end;
    unsigned char tmp;

    // Evicts the targeted addresses from the cache and moves them to DRAM,
    // ensuring that subsequent accesses to those addresses are served from DRAM
    clflush((void *) addr_A);
    clflush((void *) addr_B);

    mfence(); // Ensures that all memory operations complete before starting the timing measurement

    start = get_time();   // Starts the timer

    // Performs read operations to bring the data into the L1 cache
    tmp = *addr_A;
    tmp += *addr_B;

    mfence(); // Ensures that all memory operations complete before finishing the timing measurement

    end = get_time(); // Stops the timer
    return (end - start);   // Computes the time taken to access the two addresses from DRAM
}

/*
 * phys_to_bankid
 *
 * Computes the bank id of a physical address
 *
 * Inputs: phys_ptr: a physical address; candidate: the bank function derived from part3
 * Output: bank index
 *
 */

uint64_t phys_to_bankid(uint64_t phys_ptr, uint8_t candidate)
{
    static std::array<std::function<uint64_t(uint64_t)>, 3> functions = {

        // candidate 0
        [](uint64_t x) {
            return ((get_bit(x, 14) ^ get_bit(x, 17)) << 3) | 
                   ((get_bit(x, 15) ^ get_bit(x, 18)) << 2) | 
                   ((get_bit(x, 16) ^ get_bit(x, 19)) << 1) |
                   ((get_bit(x, 7) ^ get_bit(x, 8) ^ get_bit(x, 9) ^
                     get_bit(x, 12) ^ get_bit(x, 13) ^
                     get_bit(x, 15) ^ get_bit(x, 16)));
        },

        // candidate 1
        [](uint64_t x) {
            return ((get_bit(x, 15) ^ get_bit(x, 18)) << 3) | 
                   ((get_bit(x, 16) ^ get_bit(x, 19)) << 2) | 
                   ((get_bit(x, 17) ^ get_bit(x, 20)) << 1) |
                   ((get_bit(x, 7) ^ get_bit(x, 8) ^ get_bit(x, 9) ^
                     get_bit(x, 12) ^ get_bit(x, 13) ^
                     get_bit(x, 18) ^ get_bit(x, 19)));
        },

        // candidate 2
        [](uint64_t x) {
            return ((get_bit(x, 13) ^ get_bit(x, 17)) << 3) | 
                   ((get_bit(x, 14) ^ get_bit(x, 18)) << 2) | 
                   ((get_bit(x, 15) ^ get_bit(x, 19)) << 1) |
                   ((get_bit(x, 7) ^ get_bit(x, 8) ^ get_bit(x, 9) ^
                     get_bit(x, 12) ^ get_bit(x, 13) ^
                     get_bit(x, 20) ^ get_bit(x, 21)));
        },
    };

    return functions[candidate](phys_ptr) & 0xF;
}

/*
 * phys_to_rowid
 *
 * Computes the row id of a physical address
 *
 * Inputs: phys_ptr: a physical address;
 * Output: row index
 *
 */

uint64_t phys_to_rowid(uint64_t phys_ptr){
	return (phys_ptr & ROW_MASK) >> __builtin_ctzl(ROW_MASK);
}

/*
 * phys_to_colid
 *
 * Computes the column id of a physical address
 *
 * Inputs: phys_ptr: a physical address;
 * Output: column index
 *
 */

uint64_t phys_to_colid(uint64_t phys_ptr){
    return (phys_ptr & COL_MASK) >> __builtin_ctzl(COL_MASK);
}

