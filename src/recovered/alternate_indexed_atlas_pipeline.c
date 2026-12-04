#include "alternate_indexed_atlas_pipeline.h"
#include "alternate_indexed_atlas_resource.h"
#include "alternate_glyph_atlas_batch.h"
#include <stdint.h>
int t64v_alternate_indexed_atlas_pipeline(const uint8_t *resource,
    size_t resource_bytes, uint8_t *scratch_atlas, size_t scratch_bytes,
    uint8_t *out_tiles, size_t out_bytes, int nonzero_mode)
{
    unsigned width,height,gate;
    int rc;
    if (resource==0 || resource_bytes<8U) return -1;
    gate=((unsigned)resource[4]<<8)|resource[5];
    if (gate==0U || nonzero_mode!=0) return 1;
    width=((unsigned)resource[0]<<8)|resource[1];
    height=((unsigned)resource[2]<<8)|resource[3];
    if (width!=256U || height!=64U || scratch_atlas==0 || out_tiles==0 ||
        scratch_bytes<32768U || out_bytes<20480U) return -1;
    /* Require disjoint caller buffers before any output writes. */
    {
        uintptr_t r=(uintptr_t)resource,a=(uintptr_t)scratch_atlas,
                  t=(uintptr_t)out_tiles;
        if ((r<=a && a-r<resource_bytes) || (a<r && r-a<32768U) ||
            (r<=t && t-r<resource_bytes) || (t<r && r-t<20480U) ||
            (a<=t && t-a<32768U) || (t<a && a-t<20480U)) return -1;
    }
    /* Decode can fail on malformed resource, leaving tiles untouched. */
    rc=t64v_alternate_indexed_atlas_resource(resource,resource_bytes,
        scratch_atlas,scratch_bytes,0);
    if (rc!=0) return rc;
    return t64v_alternate_glyph_atlas_batch(scratch_atlas,scratch_bytes,
        out_tiles,out_bytes);
}
