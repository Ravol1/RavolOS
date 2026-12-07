#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stdint.h>

#include "boot/multiboot2.h"


typedef enum {
    FB_INIT_OK = 0,
    FB_INIT_UNSUPPORTED_COLOR_MODE = -1,
    FB_INIT_PITCH_NOT_ALIGNED = -2,
    FB_INIT_ADDRESS_OUT_OF_RANGE = -3,
    FB_INIT_NO_FRAMEBUFFER = -4,
    FB_INIT_MEMMAP_FAILED = -5,
    FB_INIT_UNSUPPORTED_SCREEN_SIZE = -6,
} fb_init_status;


typedef struct {
    volatile uint32_t* base;        // Base address of the linear framebuffer

    uint32_t pitch_pixels;          // Row stride measured in 32-bit pixels
    uint32_t width;                 // Horizontal resolution in 32-bit pixels
    uint32_t height;                // Vertical resolution in 32-bit pixels
    uint32_t row_padding;           // pitch_pixels - width
    uint8_t  bpp;                   // Bytes per pixel (4 expected).

	uint32_t size_pixel;            // Size of the framebuffer in pixel units

    fb_init_status status;
} fb_info_t;



void fb_putpixel(uint32_t x, uint32_t y, uint32_t RGB);
void fb_invert_pixel(uint32_t x, uint32_t y);
void fb_fill(uint32_t RGB);
void fb_copy_line(uint32_t dest, uint32_t src);
void fb_fill_line(uint32_t line, uint32_t RGB);
fb_info_t* fb_init(mb2_framebuffer_t* mb2_fb);



#endif