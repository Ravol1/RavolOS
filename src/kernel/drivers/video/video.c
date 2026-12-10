#include "video.h"

#include <stdarg.h>
#include <stdbool.h>
#include <ltostr.h>

#include "drivers/video/vga/vga.h"
#include "drivers/video/framebuffer/framebuffer_text.h"
#include "drivers/video/tty/tty.h"



static bool initialized = false;


text_ops_t vga_ops = {
    .putch = vga_putc,
    .clr = vga_clear_screen,
    .scroll = vga_scroll,
    .move_cursor = vga_move_cursor
};

text_ops_t fb_text_osp = {
    .putch = fb_text_putc,
    .clr = fb_text_clear_screen,
    .scroll = fb_text_scroll,
    .move_cursor = fb_move_cursor
};


static text_ops_t* current_text_ops;

static tty_t* tty; 


uint32_t fg = 0xFFFFFFFF;
uint32_t bg = 0x00000000;



void set_text_color(uint32_t new_fg, uint32_t new_bg) {
    fg = new_fg;
    bg = new_bg;
}


void kputc(char character){
    tty_putc(tty, character, fg, bg);
}


void kprint_decimal(long int number){
    char str[66];
    ltostr(number, 10, str, 66);

    for(const char* i = str; *i != 0; ++i){
        kputc(*i);
    }
}


void kprint_hex(long int number){
    char str[66];
    ltostr(number, 16, str, 66);
    kputc('0'); kputc('x');

    for(const char* i = str; *i != 0; ++i){
        kputc(*i);
    }
}



void kprintf(const char* fmt, ...){
    if (!initialized) return;

    va_list args;
    va_start(args, fmt);

    for (const char* p = fmt; *p != '\0'; p++) {
        if (*p != '%') {
            kputc(*p);
            continue;
        }

        p++; // Move past '%'

        switch (*p) {
            case 's': {
                const char* str = va_arg(args, const char*);

                for(const char* i = str; *i != 0; ++i){
                    kputc(*i);
                }

                break;
            }
            case 'd':
            case 'i': {
                int val = va_arg(args, int);
                kprint_decimal(val);
                break;
            }
            
            case 'x': {
                unsigned int val = va_arg(args, unsigned int);
                kprint_hex(val);
                break;
            }
            case 'c': {
                char c = (char) va_arg(args, int); // `char` is promoted to `int` in varargs
                kputc(c);
                break;
            }
            case 'p':{
                unsigned int val = va_arg(args, unsigned int);
                char str[66];
                ltostr(val, 16, str, 66);

                for(const char* i = str; *i != 0; ++i){
                    kputc(*i);
                }

                break;
            }
            case '%': {
                kputc('%'); // Escaped percent "%%"
                break;
            }
            default: {
                // Unknown specifier, just print it
                kputc('%');
                kputc(*p);
                break;
            }
        }
    }

    va_end(args);
}



void clear_screen(){
    current_text_ops->clr();
}



void set_video_mode(video_mode_t mode){
    switch(mode) {
    case VIDEO_MODE_VGA:
        current_text_ops = &vga_ops;
        break;

        
    case VIDEO_MODE_FRAMEBUFFER:
        current_text_ops = &fb_text_osp;
        break;
    }
}



static text_buffer_info_t* init_vga_text_layer() {
    text_buffer_info_t* buffer_info = vga_init();

    if (buffer_info != NULL)
        current_text_ops = &vga_ops;

    return buffer_info;
}


static text_buffer_info_t* init_fb_text_layer(const fb_info_t* fb_info) {
    text_buffer_info_t* buffer_info = fb_text_init(fb_info);

    if (buffer_info != NULL)
        current_text_ops = &fb_text_osp;

    return buffer_info;
}



video_init_status_t video_init(video_mode_t video_mode, const fb_info_t* fb_info){
    text_buffer_info_t* buffer_info = 0;
    bool vga_fallback = false;

    switch (video_mode)
    {
    case VIDEO_MODE_VGA:
        buffer_info = init_vga_text_layer();
        if (buffer_info == NULL) return VIDEO_INIT_TEXT_LAYER_FAILED;

        break;
    
    case VIDEO_MODE_FRAMEBUFFER:
        buffer_info = init_fb_text_layer(fb_info);
        if (buffer_info == NULL) {
            buffer_info = init_vga_text_layer();

            if (buffer_info == NULL) return VIDEO_INIT_TEXT_LAYER_FAILED;

            vga_fallback = true;
        }

        break;


    default:
        return VIDEO_INIT_UNSUPPORTED_MODE;
        break;
    }


    tty = new_tty(buffer_info->width, buffer_info->height, current_text_ops);
    if (tty == NULL) return VIDEO_INIT_TTY_FAILED;

    activate_tty(tty->index);
    initialized = true;

    if (vga_fallback)
        return VIDEO_INIT_VGA_FALLBACK;

    return VIDEO_INIT_OK;
}