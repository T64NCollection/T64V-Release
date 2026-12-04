#include "alternate_glyph_rgba8888_batch.h"
#include <stdint.h>
int t64v_alternate_glyph_rgba8888_batch(const uint8_t *rgba16_tiles,
    size_t input_bytes, uint8_t *rgba8888_tiles, size_t output_bytes)
{
    size_t i;
    if (rgba16_tiles==0 || rgba8888_tiles==0 ||
        input_bytes<20480U || output_bytes<40960U) return -1;
    {
        uintptr_t a=(uintptr_t)rgba16_tiles,b=(uintptr_t)rgba8888_tiles;
        /* Use the actual spans read/written, not oversized caller capacities.
         * Subtraction avoids address-end overflow and rejects all aliasing. */
        if ((a<=b && b-a<20480U) || (b<a && a-b<40960U)) return -1;
    }
    for (i=0;i<10240U;++i) {
        uint16_t p=(uint16_t)(((uint16_t)rgba16_tiles[2U*i]<<8)|rgba16_tiles[2U*i+1U]);
        unsigned r=(p>>11)&31U,g=(p>>6)&31U,b=(p>>1)&31U;
        rgba8888_tiles[4U*i]=(uint8_t)((r<<3)|(r>>2));
        rgba8888_tiles[4U*i+1U]=(uint8_t)((g<<3)|(g>>2));
        rgba8888_tiles[4U*i+2U]=(uint8_t)((b<<3)|(b>>2));
        rgba8888_tiles[4U*i+3U]=(p&1U)?255U:0U;
    }
    return 0;
}
