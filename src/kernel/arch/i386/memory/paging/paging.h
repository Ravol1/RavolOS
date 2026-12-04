#ifndef PAGING_H
#define PAGING_H

#include <stddef.h>



/*
 * Page-table flags for 4 KB mappings.
 */
typedef enum{
	PAGE_ATTR_PRESENT = 0x01,
	PAGE_ATTR_READONLY = 0x00,
	PAGE_ATTR_READWRITE = 0x02,
	PAGE_ATTR_SUPERVISOR = 0x00,
	PAGE_ATTR_USER = 0x04,
	PAGE_ATTR_PWT = 0x08,
	PAGE_ATTR_PCD = 0x10,
	PAGE_ATTR_ACCESSED = 0x20,
	PAGE_ATTR_DIRTY = 0x40,
	PAGE_ATTR_PAT_AVAIL = 0x80,
	PAGE_ATTR_GLOBAL = 0x0100,
} page_attributes_t;



void* page_identity_map(void* addr, size_t size, page_attributes_t tab_attributes);
void page_init(void);
void setup_stack_guard(void);

#endif