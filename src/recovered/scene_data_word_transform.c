#include "scene_data_word_transform.h"
#include <stdint.h>
#include <stddef.h>

uint32_t t64v_original_scene_data_seed(uint32_t length_bytes) {
    /* MIPS 0x8000CDF0..0x8000CEBC, explicit BE stack-byte order. */
    uint32_t w=length_bytes+UINT32_C(0x19690805);
    uint32_t b0=(w>>24)&255U, b1=(w>>16)&255U;
    uint32_t b2=(w>>8)&255U, b3=w&255U;
    uint32_t p0=((b0&15U)<<4)|((b0&240U)>>4);
    uint32_t p1=((b1&85U)<<1)|((b1&170U)>>1);
    uint32_t p2=((b2&204U)>>2)|((b2&51U)<<2);
    uint32_t p3=((b3&85U)<<1)|((b3&170U)>>1);
    uint32_t value=(p3 ^ ((p0^p2)<<11) ^ p1);
    if(value==0U)value=(length_bytes-1U)*(length_bytes-2U);
    return (value<<7)^value;
}

int t64v_original_scene_data_word_transform(uint32_t *dst,
    const uint32_t *src,uint32_t bytes,uint32_t capacity_words) {
    uint32_t i,count,seed;
    uintptr_t d,s,range;
    /* Original confirmed callsite lengths are 360 and 2292 bytes;
     * bound to this envelope and require distinct aligned buffers. */
    if(!dst || !src || bytes>2292U || (bytes&UINT32_C(0x80000000)))return -1;
    count=(bytes+3U)>>2;
    if(count>capacity_words)return -1;
    d=(uintptr_t)dst;s=(uintptr_t)src;
    if((d&3U)||(s&3U))return -1;
    range=(uintptr_t)count*sizeof(uint32_t);
    if(range>0U && (d>UINTPTR_MAX-range || s>UINTPTR_MAX-range ||
       (d<s+range && s<d+range)))return -1;
    seed=t64v_original_scene_data_seed(bytes);
    for(i=0;i<count;i++) {
        uint32_t value=src[i];
        /* Exact source: NOR v0,zero; SUBU by word index;
           XOR with prior raw source word. Both unrolled paths
           use the ORIGINAL input value as next seed. */
        dst[i]=((~value)-i)^seed;
        seed=value;
    }
    return 0;
}
