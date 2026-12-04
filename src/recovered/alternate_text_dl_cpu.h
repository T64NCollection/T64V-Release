#ifndef T64V_ALTERNATE_TEXT_DL_CPU_H
#define T64V_ALTERNATE_TEXT_DL_CPU_H
#include <stddef.h>
#include <stdint.h>
/* Bounded DEVELOPER CPU interpreter of the original Fast3D alternate text
 * display-list subset, not a full N64 GPU. Original MIPS native layout and
 * character command generators supply E7/FA/06/E4/B4/B3 command pairs.
 * Texture-list addresses are private synthetic handles identifying the 40
 * original-ROM glyph textures, NOT real original N64 runtime pointers.
 * Supports a WHITE primary color, point samples, integer-pixel positions.
 * Does not emulate original combiner, blending, scissor or VI scaling.
 * Refuses ambiguous / malformed streams before changing framebuffer.
 * Return 0 on success; -1 for unsupported / malformed arguments or stream. */
/* Experimental primitive-color-modulated source text path. RDP source
 * RGBA=RRGGBBAA; for alpha==0 no glyph pixels are drawn. Nonzero alpha
 * gates an opaque output and does NOT emulate N64 translucency/coverage.
 * Legacy white API below calls this with 0xffffffff unchanged. */
int t64v_alternate_text_dl_cpu_draw_colored(
    const uint8_t *text,size_t text_bytes,
    const uint8_t *selectors,size_t selector_bytes,
    const uint8_t *widths,size_t width_bytes,
    const uint8_t *glyph_rgba8888,size_t glyph_bytes,
    uint32_t *framebuffer,size_t framebuffer_pixels,
    unsigned screen_width,unsigned screen_height,unsigned stride,
    uint32_t x,uint32_t y,uint32_t spacing,uint32_t alignment,
    uint32_t primary_rgba,size_t *out_dl_pairs);

int t64v_alternate_text_dl_cpu_draw(
    const uint8_t *text,size_t text_bytes,
    const uint8_t *selectors,size_t selector_bytes,
    const uint8_t *widths,size_t width_bytes,
    const uint8_t *glyph_rgba8888,size_t glyph_bytes,
    uint32_t *framebuffer,size_t framebuffer_pixels,
    unsigned screen_width,unsigned screen_height,unsigned stride,
    uint32_t x,uint32_t y,uint32_t spacing,uint32_t alignment,
    size_t *out_dl_pairs);
/* Same original packet validation, developer RGB source-over using
 * primitive alpha, with opaque destination (not N64 RDP blending). */
int t64v_alternate_text_dl_cpu_draw_blended_m566(
    const uint8_t *,size_t,const uint8_t *,size_t,const uint8_t *,size_t,
    const uint8_t *,size_t,uint32_t *,size_t,unsigned,unsigned,unsigned,
    uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,size_t *);
#endif
