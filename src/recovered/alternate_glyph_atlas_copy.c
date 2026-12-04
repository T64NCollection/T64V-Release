#include "alternate_glyph_atlas_copy.h"
#include <string.h>
#include <stdint.h>
int t64v_alternate_glyph_atlas_copy(const uint8_t *atlas, size_t atlas_bytes,
    size_t source_base_offset, int16_t atlas_width,
    int32_t source_row_stride, int32_t source_column,
    uint8_t *out_texture, size_t output_bytes)
{
    size_t offsets[16];
    unsigned row;
    if (atlas==NULL || out_texture==NULL || output_bytes<512U ||
        source_base_offset>atlas_bytes) return -1;
    for (row=0;row<16U;++row) {
        int64_t texel_offset=(int64_t)atlas_width *
            ((int64_t)source_row_stride+(int64_t)row) +
            (int64_t)source_column;
        int64_t byte_offset=texel_offset*2;
        /* Avoid adding a negative offset to an unsigned base. */
        if (byte_offset<0) {
            uint64_t magnitude=(uint64_t)(-byte_offset);
            if (magnitude>source_base_offset) return -1;
            offsets[row]=source_base_offset-(size_t)magnitude;
        } else {
            uint64_t magnitude=(uint64_t)byte_offset;
            if (magnitude>atlas_bytes-source_base_offset) return -1;
            offsets[row]=source_base_offset+(size_t)magnitude;
        }
        if (offsets[row]>atlas_bytes || atlas_bytes-offsets[row]<32U)
            return -1;
    }
    /* Reject overlap with any actual source row, including when the
     * destination is inside the atlas allocation. memcpy requires this. */
    for (row=0;row<16U;++row) {
        uintptr_t a=(uintptr_t)(atlas+offsets[row]);
        uintptr_t b=(uintptr_t)out_texture;
        if ((a<=b && b-a<32U) || (b<a && a-b<512U)) return -1;
    }
    for (row=0;row<16U;++row)
        memcpy(out_texture+32U*row,atlas+offsets[row],32U);
    return 0;
}
