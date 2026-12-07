#include <stdint.h>

#include "arch/i386/gdt/gdt.h"
#include "arch/i386/interrupt/idt.h"
#include "arch/i386/memory/paging/paging.h"
#include "core/timer/timer.h"
#include "drivers/io/io.h"



extern int kmain(uint32_t magic, uint8_t* mbi){


    page_init();
    gdt_init();
    set_system_clock(TICK_PER_SECOND);
    idt_init();
	io_init();


    while(1)
        asm volatile("hlt");
}    








