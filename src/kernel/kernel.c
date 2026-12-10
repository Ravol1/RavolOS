#include <stdint.h>

#include "arch/i386/gdt/gdt.h"
#include "arch/i386/interrupt/idt.h"
#include "arch/i386/memory/paging/paging.h"
#include "core/timer/timer.h"
#include "drivers/video/video.h"



extern int kmain(uint32_t magic, uint8_t* mbi){
	mb_tag_ptr tag = mbi2_get_tag(mbi, MB2_TAG_FRAMEBUFFER);


    page_init();
    gdt_init();
    set_system_clock(TICK_PER_SECOND);
    idt_init();

	fb_info_t* fb_info = fb_init(tag.framebuffer_info);
	video_init_status_t video_init_status = video_init(VIDEO_MODE_FRAMEBUFFER, fb_info);


    while(1)
        asm volatile("hlt");
}








