#pragma once

#include <stdint.h>

#include "drivers/video/text_mode_info.h"



#define VIDEO_MEMORY_START (0xB8000)
#define SCREEN_HEIGHT 25
#define SCREEN_WIDTH 80
#define SCREEN_SIZE (SCREEN_HEIGHT*SCREEN_WIDTH)
#define VIDEO_MEMORY_SIZE (2*SCREEN_SIZE)
#define VIDEO_MEMORY_LIMIT (VIDEO_MEMORY_START + VIDEO_MEMORY_SIZE)

#define CRT_INDEX_REG 0x3D4
#define CRT_DATA_REG  0x3D5
#define CURSOR_LOW_BYTE 0x0F
#define CURSOR_HIGH_BYTE 0x0E



void vga_set_fore_color(uint32_t color);
void vga_set_back_color(uint32_t color);

void vga_scroll(void);
void vga_move_cursor(unsigned int x, unsigned int y);

void vga_putc(unsigned char character, unsigned int x, unsigned int y, uint32_t fg, uint32_t bg);
void vga_clear_screen();

text_buffer_info_t* vga_init();