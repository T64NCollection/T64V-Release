#include "alternate_indexed_atlas_resource.h"
#include "alternate_indexed_atlas_expand.h"
#include <stdint.h>
int t64v_alternate_indexed_atlas_resource(const uint8_t *resource,
    size_t resource_bytes, uint8_t *out, size_t output_bytes,
    int nonzero_mode)
{
    uint32_t width,height,count,colors;
    size_t palette_offset;
    if (resource==NULL || resource_bytes<8U) return -1;
    if (resource[4]==0U && resource[5]==0U) return 1;
    if (nonzero_mode!=0) return 1;
    width=((uint32_t)resource[0]<<8)|resource[1];
    height=((uint32_t)resource[2]<<8)|resource[3];
    colors=((uint32_t)resource[6]<<8)|resource[7];
    if (width==0U || width>32767U || height==0U || height>32767U ||
        colors==0U || colors>256U) return -1;
    count=width*height;
    if (count>resource_bytes-8U) return -1;
    palette_offset=8U+(size_t)count;
    if ((size_t)colors>(resource_bytes-palette_offset)/2U) return -1;
    /* Existing decoder uses 256-color caller-owned palette span; for
     * shorter original palettes, materialize a 512-byte bounded table. */
    {
        uint8_t palette[512]={0};
        uint32_t i;
        for (i=0;i<colors*2U;++i)palette[i]=resource[palette_offset+i];
        for (i=0;i<count;++i)
            if (resource[8U+i]>=colors) return -1;
        return t64v_alternate_indexed_atlas_expand(resource,
            resource_bytes,palette,sizeof(palette),out,output_bytes,0);
    }
}
