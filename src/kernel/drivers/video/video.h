#ifndef VIDEO_H
#define VIDEO_H

#include <stdbool.h>
#include <stdint.h>

#include "drivers/video/framebuffer/framebuffer.h"


typedef void (*clr_fn_t)(void);
typedef void (*putch_fn_t)(unsigned char, unsigned int, unsigned int, uint32_t, uint32_t);
typedef void (*scroll_fn_t)(void);
typedef void (*move_cursot_fn_t)(unsigned int, unsigned int);


typedef struct {
    putch_fn_t          putch;
    clr_fn_t            clr;
    scroll_fn_t         scroll;
    move_cursot_fn_t    move_cursor;
} text_ops_t;


typedef enum {
    VIDEO_MODE_VGA,
    VIDEO_MODE_FRAMEBUFFER
} video_mode_t;




void kprintf(const char* fmt, ...);
void kputc(char character);
void clear_screen(void);

void set_video_mode(video_mode_t mode);

void video_init(fb_info_t* fb_info);


#endif