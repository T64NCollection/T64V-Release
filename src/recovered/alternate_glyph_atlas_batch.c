#include "alternate_glyph_atlas_batch.h"
#include "alternate_glyph_atlas_copy.h"
#include "alternate_glyph_atlas_layout.h"
#include <stdint.h>
int t64v_alternate_glyph_atlas_batch(const uint8_t *atlas,
    size_t atlas_bytes, uint8_t *out_textures, size_t output_bytes)
{
    unsigned i;
    uint32_t offset;
    if (atlas==0 || out_textures==0 || atlas_bytes<32768U ||
        output_bytes<20480U) return -1;
    /* Avoid aliasing: original game uses distinct source and output. */
    {
        uintptr_t a=(uintptr_t)atlas,b=(uintptr_t)out_textures;
        if ((a<=b && b-a<32768U) || (b<a && a-b<20480U)) return -1;
    }
    for (i=0;i<40U;++i) {
        if (t64v_alternate_glyph_atlas_tile_offset(i,&offset)!=0 ||
            offset>atlas_bytes || atlas_bytes-offset<7712U) return -1;
    }
    for (i=0;i<40U;++i) {
        (void)t64v_alternate_glyph_atlas_tile_offset(i,&offset);
        if (t64v_alternate_glyph_atlas_copy(atlas,atlas_bytes,offset,
            256,0,0,out_textures+512U*i,512U)!=0) return -1;
    }
    return 0;
}
