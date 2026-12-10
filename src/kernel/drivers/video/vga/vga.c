#include <ltostr.h>
#include "vga.h"
#include "drivers/io/io.h"


uint8_t video_mode;

volatile uint16_t* video_memory = (volatile uint16_t*)VIDEO_MEMORY_START;

static text_buffer_info_t this_info;



uint8_t rgb_to_vga_fore(uint32_t RGB) {
    uint8_t B = RGB & 0xFF;
    uint8_t G = (RGB >> 8) & 0xFF;
    uint8_t R = (RGB >> 16) & 0xFF;

    uint8_t Y = (77 * R + 150 * G + 29 * B) >> 8;

    // Prevent dark gray from becoming black
    if (R > 45 && R < 120 && G > 45 && G < 120 && B > 45 && B < 120) {
        return 0x08;    // Dark Gray
    }

    uint8_t intensity = (Y>128) ? 1 : 0;
    uint8_t threshold = intensity ? 128 : 85;

    uint8_t r_bit = (R >= threshold) ? 1 : 0;
    uint8_t g_bit = (G >= threshold) ? 1 : 0;
    uint8_t b_bit = (B >= threshold) ? 1 : 0; 

    // Correction for brown
    if(!intensity && r_bit && G >= 40 && G < 130 && B < 40) {
        return 0x06;    // Brown
    }

    return (intensity << 3) | (r_bit << 2) | (g_bit << 1) | b_bit;
}

uint8_t rgb_to_vga_back(uint32_t RGB){
    uint8_t B = RGB & 0xFF;
    uint8_t G = (RGB >> 8) & 0xFF;
    uint8_t R = (RGB >> 16) & 0xFF;

    uint8_t r_bit = (R >= 85) ? 1 : 0;
    uint8_t g_bit = (G >= 85) ? 1 : 0;
    uint8_t b_bit = (B >= 85) ? 1 : 0;

    // Correction for brown
    if (r_bit && G >= 40 && G < 130 && B < 40) {
        return 6; // Brown
    }

    return (r_bit << 2) | (g_bit << 1) | b_bit;
}


void vga_set_fore_color(uint32_t color) {
    /**
     * Bit 7    =   Blink (Unchanged)
     * Bit 4-6  =   Background color (Unchenged)
     * Bit 0-3  =   Foreground color
     */
    video_mode = (video_mode & 0xF0) | rgb_to_vga_fore(color);
}

void vga_set_back_color(uint32_t color) {
    /**
     * Bit 7    =   Blink (Unchanged)
     * Bit 4-6  =   Background color
     * Bit 0-3  =   Foreground color (Unchanged)
     */
    video_mode = (video_mode & 0x80) | rgb_to_vga_back(color) << 4 | (video_mode & 0x0F);
}


void vga_scroll(){
    uint16_t last_row = SCREEN_SIZE - SCREEN_WIDTH;
    for(uint16_t i = 0; i < last_row; ++i){
        video_memory[i] = video_memory[i + SCREEN_WIDTH];
    }

    for (size_t i = last_row; i < SCREEN_SIZE; ++i)
    {
        video_memory[i] = ' ' | ((uint16_t) video_mode << 8);
    }
    
}


void vga_move_cursor(unsigned int x, unsigned int y){
    unsigned int offset = y * SCREEN_WIDTH + x;

    outb(CRT_INDEX_REG, CURSOR_LOW_BYTE);
    outb(CRT_DATA_REG, offset & 0x00FF);
    outb(CRT_INDEX_REG, CURSOR_HIGH_BYTE);
    outb(CRT_DATA_REG, (offset >> 8) & 0xFF);
}



void vga_putc(unsigned char character, unsigned int x, unsigned int y, uint32_t fg, uint32_t bg){
    unsigned int linear_position = y*SCREEN_WIDTH + x;

    if(character == 0){
        return;
    }


    vga_set_fore_color(fg);
    vga_set_back_color(bg);


    video_memory[linear_position] = character | ((uint16_t)video_mode << 8);
}


void vga_clear_screen(){
    for(uint16_t i = 0; i<SCREEN_SIZE; ++i){
        video_memory[i] = ' ' | ((uint16_t)video_mode << 8); 
    }
}

text_buffer_info_t* vga_init(){
    video_mode = 0x0F;      // Light gray over black
    

    vga_move_cursor(0, 0);
    vga_clear_screen();


    this_info.width = SCREEN_WIDTH;
    this_info.height = SCREEN_HEIGHT;

    return &this_info;
}
