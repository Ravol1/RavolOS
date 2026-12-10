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

typedef enum {
    VIDEO_INIT_OK = 0,
    VIDEO_INIT_TTY_FAILED = -1,
    VIDEO_INIT_UNSUPPORTED_MODE = -2,
    VIDEO_INIT_TEXT_LAYER_FAILED = -3,
    VIDEO_INIT_VGA_FALLBACK = -4,

} video_init_status_t;


void kprintf(const char* fmt, ...);
void kputc(char character);
void clear_screen(void);

void set_video_mode(video_mode_t mode);

video_init_status_t video_init(video_mode_t video_mode, const fb_info_t* fb_info);


#endif