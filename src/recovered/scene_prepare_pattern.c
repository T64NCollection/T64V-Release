#include "scene_prepare_pattern.h"

/* Original N64 source 0x80022130 and 0x80022190
 * computes each signed16 output from three low
 * bits of original source mask halfword.
 */
static uint16_t original_bits(unsigned index,uint16_t flags) {
    uint32_t word=1U;
    if((flags&4U)!=0U)word|=(uint32_t)index<<11;
    if((flags&2U)!=0U)word|=(uint32_t)index<<6;
    if((flags&1U)!=0U)word|=(uint32_t)index<<1;
    return (uint16_t)word;
}

/* Original source two signed32 boundaries:
 * SLTI x,32 and BGEZ x, with mirror at63-x
 * or -1-x; the signed step is negated on bounce.
 * Inputs are always in 0..31; ±2 step preserves
 * bounded original arithmetic.
 */
static void original_advance(int *index,int *step) {
    int next=*index+*step;
    if(next>=32) {
        *step=-*step;
        next=63-next;
    } else if(next<0) {
        *step=-*step;
        next=-1-next;
    }
    *index=next;
}

int t64v_original_scene_prepare_pattern(
    uint32_t control,const uint8_t masks_be[8],
    uint8_t out[256]) {
    unsigned source_slot,sample;
    if(!masks_be || !out)return -1;
    for(source_slot=0U;source_slot<4U;source_slot++) {
        uint16_t flags=(uint16_t)(
            ((uint16_t)masks_be[source_slot*2U]<<8)|
             (uint16_t)masks_be[source_slot*2U+1U]);
        int index=(int)(control&31U);
        int step=-2;
        if((control&32U)!=0U) {
            index=31-index;
            step=2;
        }
        for(sample=0U;sample<32U;sample++) {
            uint16_t word=original_bits((unsigned)index,flags);
            unsigned offset=source_slot*64U+sample*2U;
            out[offset]=(uint8_t)(word>>8);
            out[offset+1U]=(uint8_t)word;
            original_advance(&index,&step);
        }
    }
    return 0;
}
