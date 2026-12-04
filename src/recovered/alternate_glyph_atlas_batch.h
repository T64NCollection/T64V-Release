#ifndef T64V_ALTERNATE_GLYPH_ATLAS_BATCH_H
#define T64V_ALTERNATE_GLYPH_ATLAS_BATCH_H
#include <stddef.h>
#include <stdint.h>
/* Caller-owned 256x64 RGBA16 atlas -> 40 packed 16x16 RGBA16 glyphs.
 * Returns 0 on success, -1 on invalid inputs without modifying output. */
int t64v_alternate_glyph_atlas_batch(const uint8_t *atlas,
    size_t atlas_bytes, uint8_t *out_textures, size_t output_bytes);
#endif
