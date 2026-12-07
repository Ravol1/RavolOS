#include "framebuffer.h"
#include "framebuffer_text.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>


#include "arch/i386/memory/paging/paging.h"


static bool initialized = false;

fb_info_t fb_info;



volatile uint32_t* get_address(unsigned int x, unsigned int y){
    if(x >= fb_info.width || y >= fb_info.height) return NULL;
    return fb_info.base + ((size_t)y * fb_info.pitch_pixels + x);
}



/**
 * @brief Draws a single pixel at the given coordinates.
 *
 * Does nothing if the framebuffer has not been initialized or if the
 * coordinates are invalid.
 *
 * @param x    Horizontal coordinate, in pixels.
 * @param y    Vertical coordinate, in pixels.
 * @param RGB  Fill color, in 0xXXRRGGBB format (XX is ignored).
 */
void fb_putpixel(uint32_t x, uint32_t y, uint32_t RGB){
    if(!initialized) return;

    volatile uint32_t* pixel = get_address(x, y);
    if(!pixel) return;

    *pixel = RGB;
}


/**
 * @brief Inverts the color of a single pixel.
 *
 * Does nothing if the framebuffer has not been initialized.
 * The inversion is performed by XOR-ing the pixel with 0x00FFFFFF, which
 * flips the three color channels and leaves the top byte untouched.
 * Calling it twice on the same pixel restores the original color.
 *
 * @param x  Horizontal coordinate, in pixels.
 * @param y  Vertical coordinate, in pixels.
 */
void fb_invert_pixel(uint32_t x, uint32_t y){
    if (!initialized) return;

    volatile uint32_t* pixel = get_address(x, y);

    uint32_t inverted_color = *pixel ^ 0x00FFFFFF;
    *pixel = inverted_color;
}



/**
 * @brief Fills the entire visible screen with a single color.
 *
 * Does nothing if the framebuffer has not been initialized.
 *
 * @param RGB  Fill color, in 0xXXRRGGBB format (XX is ignored).
 */
void fb_fill(uint32_t RGB){
    if(!initialized) return;


    for (uint32_t y = 0; y < fb_info.height; ++y) {
        volatile uint32_t* row = fb_info.base + (y * fb_info.pitch_pixels);
        for (uint32_t x = 0; x < fb_info.width; ++x) {
            row[x] = RGB;
        }
    }
}



/**
 *  @brief Copies one full pixel row of the framebuffer onto another.
 *
 *  Copies the whole row at y coordinate src onto the row at y coordinate
 *  dest. Does nothing if either coordinate is outside the framebuffer.
 *
 * @param dest  y coordinate of the line where to copy
 * @param src   y coordinate of the line to copy
 */
void fb_copy_line(uint32_t dest, uint32_t src) {
    if (src >= fb_info.height || dest >= fb_info.height) return;

    volatile uint32_t* dest_ptr = get_address(0, dest);
    volatile uint32_t* src_ptr = get_address(0, src);

    memcpy((void*)dest_ptr, (void*)src_ptr, fb_info.width * fb_info.bpp);
}



/**
 * @brief Fills an entire pixel row of the framebuffer with a single color.
 *
 * @param line  y coordinate of the line to fill
 * @param RGB   color to fill the line with
 */
void fb_fill_line(uint32_t line, uint32_t RGB) {
    if (line >= fb_info.height) return;
    
    for (uint32_t x = 0; x < fb_info.width; ++x) {
        fb_putpixel(x, line, RGB);
    }
}




/**
 * @brief Initializes the framebuffer using the information provided
 *        by the bootloader (Multiboot2).
 *
 * The function is idempotent: if the framebuffer has already been
 * successfully initialized, it immediately returns the current state.
 *
 * Initialization steps:
 *   1. Check whether initialization has already been performed
 *   2. Reset the global fb_info structure
 *   3. Validate the parameters provided by the bootloader
 *   4. Populate the structure with the screen geometry
 *   5. Compute the total framebuffer size
 *   6. Map the framebuffer into memory (identity mapping)
 *
 * @param mb2_fb  Pointer to the framebuffer structure provided by Multiboot2.
 *
 * @return Pointer to fb_info. The `status` field reports the outcome:
 *         - FB_INIT_OK                      initialization succeeded
 *         - FB_INIT_NO_FRAMEBUFFER          mb2_fb is NULL
 *         - FB_INIT_UNSUPPORTED_COLOR_MODE  unsupported color depth
 *         - FB_INIT_PITCH_NOT_ALIGNED       pitch not aligned to 4 bytes
 *         - FB_INIT_ADDRESS_OUT_OF_RANGE    address exceeds 32 bits
 *         - FB_INIT_UNSUPPORTED_SCREEN_SIZE total size exceeds 32 bits
 *         - FB_INIT_MEMMAP_FAILED           page mapping failed
 */
fb_info_t* fb_init(mb2_framebuffer_t* mb2_fb) {
    // If already initialized, return current state
    if(initialized) return &fb_info;

    // Reset the structure
    memset(&fb_info, 0, sizeof(fb_info_t));


    /*
     *  Validate the bootloader parameters
     */

    // The bootloader did not provide any framebuffer
    if(mb2_fb == NULL){
        fb_info.status = FB_INIT_NO_FRAMEBUFFER;
        return &fb_info;
    }

    // Only 32-bit color depth (4 bytes per pixel) is supported
    if (mb2_fb->framebuffer_bpp != 32) {
        fb_info.status = FB_INIT_UNSUPPORTED_COLOR_MODE;
        return &fb_info;
    }

    // Pitch must be 4-byte aligned to allow direct uint32_t pointer indexing
    if ((mb2_fb->framebuffer_pitch % 4) != 0) {
        fb_info.status = FB_INIT_PITCH_NOT_ALIGNED;
        return &fb_info;
    }

    // If the address exceeds 32 bits, the bootloader gave us garbage
    if (mb2_fb->framebuffer_addr >> 32) {
        fb_info.status = FB_INIT_ADDRESS_OUT_OF_RANGE;
        return &fb_info;
    }



    /*
     * Populate the structure with the screen geometry
     */

    // Base address and resolution
    fb_info.base = (uint32_t *)(uintptr_t)mb2_fb->framebuffer_addr;
    fb_info.width = mb2_fb->framebuffer_width;
    fb_info.height = mb2_fb->framebuffer_height;

    // Values derived from pitch and color depth
    fb_info.pitch_pixels = mb2_fb->framebuffer_pitch / 4;           // Pitch in uint32_t units (bytes / 4)
    fb_info.row_padding = fb_info.pitch_pixels - fb_info.width;     // Extra uint32_t elements per row beyond visible width
    fb_info.bpp = mb2_fb->framebuffer_bpp / 8;                      // multiboot2 provides the value in bits per pixel
                                                                    // convert it in bytes per pixel.


    uint64_t size_byte_64 = mb2_fb->framebuffer_height * mb2_fb->framebuffer_pitch;

    // The size must be representable in 32 bits
    if (size_byte_64 >> 32) {
        fb_info.status = FB_INIT_UNSUPPORTED_SCREEN_SIZE;
        return &fb_info;
    }

    fb_info.size_pixel = (uint32_t)size_byte_64;

    // Set PCD and PWT to disable caching and use write-through so writes hit VRAM directly.
    page_attributes_t page_attributes =     PAGE_ATTR_PRESENT | PAGE_ATTR_READWRITE |
                                            PAGE_ATTR_USER | PAGE_ATTR_PCD | PAGE_ATTR_PWT;


    // Identity map the framebuffer.
    if (page_identity_map((void*)fb_info.base, fb_info.size_pixel * fb_info.bpp, page_attributes) == NULL) {
        fb_info.status = FB_INIT_MEMMAP_FAILED;

        return &fb_info;
    }


    /*
     * Initialization completed successfully
     */
    fb_info.status = FB_INIT_OK;
    initialized = true;

    return &fb_info;
}