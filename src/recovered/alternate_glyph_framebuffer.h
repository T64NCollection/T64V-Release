#ifndef T64V_ALTERNATE_GLYPH_FRAMEBUFFER_H
#define T64V_ALTERNATE_GLYPH_FRAMEBUFFER_H
#include <stddef.h>
#include <stdint.h>
/* Draw a 16x16 RGBA8888 glyph into Vita-style A8B8G8R8 CPU framebuffer.
 * Transparent pixels leave destination unchanged; opaque pixels replace it.
 * Caller owns all memory. No GXM texture upload or scene integration. */
int t64v_alternate_glyph_framebuffer_draw(const uint8_t *tiles,
    size_t tiles_bytes, unsigned tile_index, uint32_t *framebuffer,
    size_t framebuffer_pixels, unsigned width, unsigned height,
    unsigned stride, int dst_x, int dst_y);
#endif
