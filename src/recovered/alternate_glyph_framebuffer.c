#include "alternate_glyph_framebuffer.h"
#include <stdint.h>
int t64v_alternate_glyph_framebuffer_draw(const uint8_t *tiles,
    size_t tiles_bytes, unsigned tile_index, uint32_t *framebuffer,
    size_t framebuffer_pixels, unsigned width, unsigned height,
    unsigned stride, int dst_x, int dst_y)
{
    unsigned y,x;
    const uint8_t *glyph;
    if (tiles==0 || framebuffer==0 || tile_index>=40U ||
        tiles_bytes<40960U || width==0U || height==0U ||
        stride<width || (size_t)stride>framebuffer_pixels/height) return -1;
    /* Validate the full caller-owned spans without multiplying a potentially
     * untrusted framebuffer count into an overflowing byte size. */
    if (framebuffer_pixels>SIZE_MAX/sizeof(uint32_t)) return -1;
    {
        uintptr_t a=(uintptr_t)tiles,b=(uintptr_t)framebuffer;
        size_t framebuffer_bytes=framebuffer_pixels*sizeof(uint32_t);
        if ((a<=b && b-a<tiles_bytes) ||
            (b<a && a-b<framebuffer_bytes)) return -1;
    }
    glyph=tiles+(size_t)tile_index*1024U;
    for (y=0;y<16U;++y) {
        int64_t fy=(int64_t)dst_y+y;
        if (fy<0 || fy>=(int64_t)height) continue;
        for (x=0;x<16U;++x) {
            int64_t fx=(int64_t)dst_x+x;
            size_t i;
            uint32_t rgba;
            if (fx<0 || fx>=(int64_t)width) continue;
            i=4U*((size_t)y*16U+x);
            if (glyph[i+3U]==0U) continue;
            rgba=0xff000000U | ((uint32_t)glyph[i+2U]<<16) |
                ((uint32_t)glyph[i+1U]<<8) | glyph[i];
            framebuffer[(size_t)fy*stride+(size_t)fx]=rgba;
        }
    }
    return 0;
}
