#ifndef T64V_ALTERNATE_GLYPH_ATLAS_COPY_H
#define T64V_ALTERNATE_GLYPH_ATLAS_COPY_H
#include <stddef.h>
#include <stdint.h>
/* Original PC0x8001BF2C..BF5C: 16 rows x 32 bytes. The source base
 * address is the original s4 pointer expressed as an offset within a
 * caller-owned atlas byte array. No ROM or N64 RAM addresses are assumed.
 * All 16 source rows are preflighted; on failure output is untouched. */
int t64v_alternate_glyph_atlas_copy(const uint8_t *atlas, size_t atlas_bytes,
    size_t source_base_offset, int16_t atlas_width,
    int32_t source_row_stride, int32_t source_column,
    uint8_t *out_texture, size_t output_bytes);
#endif
