#include <stdint.h>
#include "paging.h"

#include "string.h"
#include "core/memory/memory.h"


#define TABLE_ENTRIES       1024
#define DIRECTORY_ENTRIES   1024

#define SIZE_4KB 0x1000
#define SIZE_4MB 0x400000

#define PTE_ADDR_MASK 0xFFFFF000

#define ALIGN_DOWN(addr, size) ((addr) & ~((size) - 1))
#define IS_ALIGNED(addr, align) (((addr) & ((align) - 1)) == 0)



/*
 * Represents a 32-bit virtual address broken down into its three fields,
 * according to the two-level paging scheme;
 */
typedef struct {
    uint32_t pd_index;       // Index of the Page Directory entry covering the address
    uint32_t pt_index;       // Index of the Page Table entry mapping the address's page
    uint32_t offset;         // Offset of the address inside the page
} virtual_addr_parts_t;




typedef uint32_t page_table_t[TABLE_ENTRIES];

/*
 * Static page structures for the kernel's temporary paging setup.
 * These tables are aligned to 4 KB boundaries, as required by the x86 MMU.
 */
static uint32_t page_directory[DIRECTORY_ENTRIES] __attribute__((aligned(0x1000)));
static page_table_t page_tables[DIRECTORY_ENTRIES] __attribute__((aligned(0x1000)));


extern void load_page_directory(uint32_t* page_dir);
extern void enable_paging(void);



/*
 * Deconstructs a 32-bit virtual address into the fields used by address
 * translation (page directory index, page table index and page offset).
 *
 *
 * @param parts pointer to the structure where the results are written
 * @param addr virtual address to deconstruct
 */
void deconstruct_virtual_address(virtual_addr_parts_t* parts, uint32_t addr){
    /*
     *  [bits 0-11]  -> offset
     *  [bits 12-21] -> index of the table entry containing the address
     *  [bits 22-31] -> index of the directory entry containing the address
     */
    parts->pd_index = addr >> 22;
    parts->pt_index = (addr >> 12) & 0x3FF;
    parts->offset = addr & 0xFFF;
}



/*
 * Remove the page immediately below the stack guard base.
 * If a stack overflow occurs, the unmapped page triggers a page fault instead of
 * corrupting the next valid mapping.
 */
void setup_stack_guard(){
    virtual_addr_parts_t page_addr_parts;
    deconstruct_virtual_address(&page_addr_parts, (uint32_t)_stack_guard);
    
    uint32_t* table = page_tables[page_addr_parts.pd_index];

    table[page_addr_parts.pt_index] = 0x00;
}


page_attributes_t get_dir_attributes(uint32_t dir_index) {
    return page_directory[dir_index] & 0xFFF;       // Lower 12 bits are the flags
}

page_attributes_t get_table_attributes(uint32_t table_index, uint32_t* tbl) {
    return tbl[table_index] & 0xFFF;                // Lower 12 bits are the flag
}



uint32_t* get_or_create_table(uint32_t pd_index) {
    uint32_t* table = page_tables[pd_index];
    uint32_t* dir_entry = &page_directory[pd_index];

    if (*dir_entry == 0) {
        if (table == NULL) {
            // TODO: Add dynamic allocation
            // Now all the pages are statically allocated, but this should NOT be final.
        }

        memset(table, 0, TABLE_ENTRIES * sizeof(uint32_t));

        *dir_entry = (uint32_t)table
        | PAGE_ATTR_PRESENT
        | PAGE_ATTR_READWRITE
        | PAGE_ATTR_USER;
    }

    return table;
}


/*
 * Maps the specified physical address to the specified virtual address
 *
 * @param virtual_addr      Virtual address, must be 4MiB aligned
 * @param physical_addr     Physical address, must be 4MiB aligned
 * @param tabs_attributes   Attributes to assign to the table entries
 *
 * @return                  0 on success, -1 if one of the addresses is not
 *                          4KiB aligned or tab_attributes sets address bits
 */
int map_table(uint32_t virtual_addr, uint32_t physical_addr, page_attributes_t tab_attributes){
    if (!IS_ALIGNED(physical_addr, SIZE_4MB) || !IS_ALIGNED(virtual_addr, SIZE_4MB)) {
        return -1;
    }

    if ((uint32_t)tab_attributes & PTE_ADDR_MASK) return -1;


    virtual_addr_parts_t page_addr_parts;
    deconstruct_virtual_address(&page_addr_parts, virtual_addr);

    uint32_t* table = get_or_create_table(page_addr_parts.pd_index);
    uint32_t base_physical_addr = ALIGN_DOWN(physical_addr, SIZE_4MB);


    for(uint32_t tab_index = 0; tab_index < TABLE_ENTRIES; ++tab_index){
        table[tab_index] = (base_physical_addr + tab_index*SIZE_4KB) | (uint32_t)tab_attributes;
    }

    return 0;
}



/*
 * Maps the specified physical address to the specified virtual address
 * using a single 4KiB page
 *
 * The page table covering the virtual address is created if it does not
 * exist yet. Only the table entry for the given page is modified; the other
 * entries of the table are left untouched.
 *
 * @param virtual_addr      Virtual address, must be 4KiB aligned
 * @param physical_addr     Physical address, must be 4KiB aligned
 * @param tab_attributes    Attributes to assign to the table entry
 *
 * @return                  0 on success, -1 if one of the addresses is not
 *                          4KiB aligned or tab_attributes sets address bits
 */
int map_page(uint32_t virtual_addr, uint32_t physical_addr, page_attributes_t tab_attributes) {
    if (!IS_ALIGNED(physical_addr, SIZE_4KB) || !IS_ALIGNED(virtual_addr, SIZE_4KB)) {
        return -1;
    }

    if ((uint32_t)tab_attributes & PTE_ADDR_MASK) return -1;

    virtual_addr_parts_t page_addr_parts;
    deconstruct_virtual_address(&page_addr_parts, virtual_addr);

    uint32_t* table = get_or_create_table(page_addr_parts.pd_index);


    table[page_addr_parts.pt_index] = physical_addr | tab_attributes;

    return 0;
}



/*
 * Identity maps a memory region: every page of the region is mapped to the
 * virtual address equal to its physical address
 *
 * The region starts at addr and spans size bytes. If size is not a multiple
 * of 4KiB it is rounded up to the next page, so the last page may extend
 * past addr + size. Missing page tables are created as needed.
 *
 * Once all the pages are mapped, the page directory is reloaded so that the
 * new mappings take effect.
 *
 * @param addr              Start address of the region, must be 4KiB aligned
 * @param size              Size of the region in bytes, must be greater than 0
 * @param tab_attributes    Attributes to assign to the table entries of
 *                          every mapped page
 *
 * @return                  addr on success, NULL if addr is not 4KiB aligned
 *                          or size is 0 or tab_attributes sets address bits
 */
void* page_identity_map(void* addr, size_t size, page_attributes_t tab_attributes) {
    if (!IS_ALIGNED((size_t)addr, SIZE_4KB)) return NULL;
    if (size == 0) return NULL;
    if ((uint32_t)tab_attributes & PTE_ADDR_MASK) return NULL;

    // Size may not be a multiple of 4KiB: round it up to the nearest.
    size_t page_n = (size - 1) / SIZE_4KB + 1;

    for (size_t i = 0, ptr = (size_t)addr; i < page_n; ++i, ptr += SIZE_4KB) {
        // map_page can only fail on alignment or invalid attributes, both validated
        // above and loop-invariant, so its return value is ignored.
        map_page(ptr, ptr, tab_attributes);
    }

    load_page_directory(page_directory);
    return addr;
}



void page_clear() {
    memset(page_directory, 0, DIRECTORY_ENTRIES * sizeof(uint32_t));
}



/*
 * Identity maps (virtual address == physical address) the whole kernel image,
 * starting from address 0 up to the end of the kernel.
 */
void page_init_kernel() {
    int necessary_tabs; // Number of Page Tables needed to cover the kernel   

    uint32_t kernel_length = (uint32_t)_kernel_end;     // End address of the kernel, used as the size of the region to map
    uint32_t divisor = (SIZE_4KB * TABLE_ENTRIES); // Memory covered by a single Page Table (4 MiB)


    if(kernel_length % divisor == 0)
        necessary_tabs = kernel_length / divisor;

    else
        necessary_tabs = kernel_length / divisor + 1;


    page_attributes_t attr =
    PAGE_ATTR_PRESENT
    | PAGE_ATTR_READWRITE
    | PAGE_ATTR_USER;


    // Map each 4 MiB block of the kernel, one Page Table at a time
    for(int i = 0; i<necessary_tabs; ++i){
        uint32_t physical_addr = i * SIZE_4KB * TABLE_ENTRIES;

        map_table(physical_addr, physical_addr, attr);
    }
}



/*
 * Initialize the page directory and the low-memory identity mapping.
 */
void page_init(){
    page_clear();               // Start from a clean directory so all unmapped regions fault until they are explicitly set up.
    page_init_kernel();         // Identity map all the kernel dedicated memory.

    // Insert the stack guard page immediately below the stack boundary.
    // A kernel stack overflow will fault instead of silently overwriting adjacent memory.
    setup_stack_guard();

    load_page_directory(page_directory);    // Load CR3 with the page directory.
    enable_paging();
}

