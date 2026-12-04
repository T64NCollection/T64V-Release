#ifndef T64V_ALTERNATE_GLYPH_ATLAS_LAYOUT_H
#define T64V_ALTERNATE_GLYPH_ATLAS_LAYOUT_H
#include <stdint.h>
/* Original 40 glyph tiles traverse four 16-pixel-high atlas strips.
 * 256-wide RGBA16 atlas, row byte stride 512, tile width 32 bytes.
 * Returns zero for valid index and fills source byte offset; -1 invalid. */
int t64v_alternate_glyph_atlas_tile_offset(unsigned tile_index,
    uint32_t *source_byte_offset);
#endif
