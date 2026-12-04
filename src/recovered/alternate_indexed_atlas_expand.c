#include "alternate_indexed_atlas_expand.h"
#include <stdint.h>
#include <string.h>
int t64v_alternate_indexed_atlas_expand(const uint8_t *resource,
    size_t resource_bytes, const uint8_t *palette_be16,
    size_t palette_bytes, uint8_t *out, size_t output_bytes,
    int nonzero_mode)
{
    int16_t width,height,gate;
    uint32_t count;
    uint32_t i;
    if (resource==NULL || resource_bytes<8U) return -1;
    width=(int16_t)(((uint16_t)resource[0]<<8)|resource[1]);
    height=(int16_t)(((uint16_t)resource[2]<<8)|resource[3]);
    gate=(int16_t)(((uint16_t)resource[4]<<8)|resource[5]);
    if (gate==0 || nonzero_mode!=0) return 1;
    if (width<=0 || height<=0 || palette_be16==NULL ||
        palette_bytes<512U || out==NULL) return -1;
    count=(uint32_t)width*(uint32_t)height;
    if ((size_t)count>resource_bytes-8U ||
        (size_t)count>output_bytes/2U) return -1;
    /* Original loop traverses backward. Source and output are separate
     * allocations in the original resource loader. Do not alias. */
    {
        uintptr_t r=(uintptr_t)resource,p=(uintptr_t)palette_be16,
                  o=(uintptr_t)out;
        size_t used_resource=8U+(size_t)count;
        size_t used_output=2U*(size_t)count;
        /* Output must not overwrite either input, including the palette.
         * Check only the spans actually read/written, without end sums. */
        if ((r<=o && o-r<used_resource) ||
            (o<r && r-o<used_output) ||
            (p<=o && o-p<512U) ||
            (o<p && p-o<used_output)) return -1;
    }
    for (i=count;i!=0U;) {
        uint32_t idx=resource[8U+(size_t)(--i)];
        out[2U*i]=palette_be16[2U*idx];
        out[2U*i+1U]=palette_be16[2U*idx+1U];
    }
    return 0;
}
