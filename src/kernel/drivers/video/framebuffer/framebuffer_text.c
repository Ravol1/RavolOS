#include "framebuffer_text.h"

#include <stdbool.h>
#include <string.h>

#include "framebuffer.h"



static bool initialized = false;
static bool cursor_printed = false;

static text_buffer_info_t this_info;


#define DEFAULT_FG 0xFFFFFFFF   // White
#define DEFAULT_BG 0xFF000000   // Black

#define Y_PADDING ((FONT_HEIGHT)/4)


static unsigned int cursor_x = 0;
static unsigned int cursor_y = 0;



/**
 * @brief Inverts the colors of a single character cell.
 *
 * Converts the (column, row) cell coordinate into a pixel origin and
 * calls fb_invert_pixel() on every pixel in a FONT_WIDTH x FONT_HEIGHT
 * block. Useful for drawing a block cursor or a selection highlight.
 *
 * Does nothing if the text layer is uninitialized or the cell lies
 * outside the text grid.
 *
 * @param x Cell column (0-based, in character cells).
 * @param y Cell row (0-based, in character cells).
 */
void invert_cell_colors(uint32_t x, uint32_t y) {
    // Do nothing if fb_text_init() hasn't been called.
    if(!initialized) return;

    // Ignore cells outside the text grid.
    if (x >= this_info.width || y >= this_info.height) return;


    // Top-left pixel of the cell, from the cell coordinate and font size.
    unsigned int pixel_x = x * FONT_WIDTH;
    unsigned int pixel_y = y * FONT_HEIGHT;

    // Iterate on every pixel in the cell, row by row.
    for (int i = 0; i < FONT_HEIGHT; ++i){
        for(int j = 0; j < FONT_WIDTH; ++j){
            // Absolute framebuffer coordinates of the current pixel.
            unsigned int px = pixel_x + j;
            unsigned int py = pixel_y + i;
            
            fb_invert_pixel(px, py);
        }
    }
}



/**
 * @brief Sets the stored text cursor position.
 *
 * Does nothing if the text layer is uninitialized.
 *
 * @param x New cursor column (in character cells).
 * @param y New cursor row (in character cells).
 */
void fb_move_cursor(unsigned int x, unsigned int y) {
    // Do nothing if fb_text_init() hasn't been called.
    if (!initialized) return;

    cursor_x = x;
    cursor_y = y;
}



/**
 * @brief Clears the whole screen to the default background color.
 */
void fb_text_clear_screen() {
    fb_fill(DEFAULT_BG);
    cursor_printed = false;
}



/**
 * @brief Scrolls the text display up by one text line.
 *
 * Each pixel row is replaced by the pixel row one text line
 * (FONT_HEIGHT + Y_PADDING pixel rows) below it, which moves all text up by
 * one line and discards the top line. The vacated last text line is then
 * cleared to the default background color.
 * Does nothing if the text layer has not been initialized.
 */
void fb_text_scroll(){
    // Do nothing if fb_text_init() hasn't been called.
    if(!initialized) return;


    unsigned int y = 0;

    // Height of one text line in pixels, including inter-line padding.
    const unsigned int line_height = FONT_HEIGHT + Y_PADDING;

    // Pixel row where the copy phase stops (all lines except the last).
    const unsigned int scroll_end  = (this_info.height - 1) * line_height;

    // Total pixel height of the text area.
    const unsigned int screen_end  = this_info.height * line_height;


    // Shift the contents of the screen up by one text line (line_height pixel rows):
    // each row takes the contents of the row line_height below it.
    // Rows are processed top to bottom so a source row is never
    // overwritten before it has been copied.
    for ( ; y < scroll_end; ++y) {
        fb_copy_line(y, y+line_height);
    }

    // Clear the remaining rows (the now-empty last text line).
    for ( ; y < screen_end; ++y) {
        fb_fill_line(y, DEFAULT_BG);
    }
}



/**
 * @brief Draws a single character at a text-grid position.
 *
 * @param c  Character to draw. Characters below FONT_FIRST_CHAR are ignored.
 * @param x  Column in the text grid (not pixels).
 * @param y  Row in the text grid (not pixels).
 * @param fg Foreground color (set bits of the glyph).
 * @param bg Background color (clear bits of the glyph).
 *
 * Does nothing if the text layer is uninitialized, the character has no
 * glyph, or the position is outside the text grid.
 */
void fb_text_putc(unsigned char c, unsigned int x, unsigned int y, uint32_t fg, uint32_t bg) {
    // Do nothing if fb_text_init() hasn't been called.
    if (!initialized) return;

    // Ignore characters that have no glyph in the font table.
    if (c < FONT_FIRST_CHAR) return;

    // Ignore positions outside the text grid.
    if(x >= this_info.width || y >= this_info.height) return;

    // Glyph bitmap: one byte per pixel row, one bit per pixel column.
    char* font_data = (char*)font8x8_basic[c - FONT_FIRST_CHAR];

    // Convert grid coordinates to the glyph's top-left pixel position.
    unsigned int pixel_x = x * FONT_WIDTH;
    unsigned int pixel_y = y * (FONT_HEIGHT + Y_PADDING);


    // Iterate over each pixel row of the glyph.
    for (int i = 0; i < FONT_HEIGHT; ++i){
        uint8_t row = font_data[i];

        // Iterate over each pixel column within the row.
        for (int j = 0; j < FONT_WIDTH; ++j){
            unsigned int px = pixel_x + j;
            unsigned int py = pixel_y + i;

            // The most significant bit is the leftmost pixel of the row.
            if((0x80 >> j) & row)
                fb_putpixel(px, py, fg);
            
            else
                fb_putpixel(px, py, bg);
            
        }
    }
}



/**
 * @brief Initializes the text layer on top of a framebuffer.
 *
 * Computes the text grid dimensions (in characters) from the framebuffer's
 * pixel dimensions and the font size.
 * The function is idempotent: if the framebuffer has already been
 * successfully initialized, it immediately returns the current state.
 *
 *
 * @param fb_info Framebuffer description.
 * @return Pointer to the text buffer info (grid width and height in
 *         characters). The pointer refers to internal static storage.
 */
text_buffer_info_t* fb_text_init(const fb_info_t* fb_info){
    if(initialized) return &this_info;
    if (fb_info == NULL) return NULL;
    if (fb_info->status != FB_INIT_OK) return NULL;


    this_info.width = fb_info->width / FONT_WIDTH;
    this_info.height = fb_info->height / (FONT_HEIGHT + Y_PADDING);
    
    initialized = true;
    return &this_info;
}