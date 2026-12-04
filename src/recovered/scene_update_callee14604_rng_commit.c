#include "scene_update_callee14604_rng_commit.h"
#include "rng.h"
#include <stdint.h>
static int16_t original_s16(const uint8_t p[2]) {
    return (int16_t)(uint16_t)(((uint16_t)p[0]<<8)|p[1]);
}
int t64v_original_update_callee14604_rng_commit(
        T64VOriginalUpdateCallee14604RngCommit *s) {
    T64VOriginalUpdateCallee14604RngCommit n;
    int32_t row;
    uint16_t rng16;
    uint32_t ratio,selector,remainder,ptr;
    if(!s || s->unequal.average.prefix.source_incoming_ra!=UINT32_C(0x80015588))
        return -1;
    row=(int32_t)original_s16(s->source_scene28_be2);
    if(row<0 || row>=3)return -1;
    n=*s;
    if(t64v_original_update_callee14604_average_unequal(&n.unequal)!=0 ||
       n.unequal.source_stop_pc!=UINT32_C(0x80014740))return -1;
    /* Source 0x14740 original JAL0x8000EF70 invokes previously
     * N64 ROM MIPS/native-verified owner RNG with global seed RAM
     * 0x800415D4. Genuine JAL delay original SW a1,24(SP).
     * Original0x14748..14760 computes (u16*93)>>16. */
    n.source_stack_a1_after_rng=n.unequal.average.prefix.source_scene_a0_address;
    rng16=t64v_rng_next_u16(&n.source_rng_seed32);
    ratio=((uint32_t)rng16*93U)>>16;
    /* Real signed DIV t3=ratio by a3=31, MFLO quotient MFHI
     * remainder. Original ratio0..92 so unsigned arithmetic is
     * equivalent to signed source MIPS in the supported region. */
    selector=ratio/31U;
    remainder=ratio%31U;
    if(selector>2U)return -1;
    ptr=n.source_owner_table_ptrs12[(uint32_t)row*4U+selector];
    if((ptr&3U)!=0U || ptr<UINT32_C(0x80000000) ||
       ptr>=UINT32_C(0x81000000))return -1;
    n.source_rng_v0=(uint32_t)rng16;
    n.source_rng_quotient=selector;
    n.source_rng_remainder=remainder;
    n.source_selected_a2=ptr;
    n.source_global_800dd554=n.source_selected_table_words32[remainder];
    n.source_return_v0=(uint32_t)rng16;
    n.source_return_ra=n.unequal.average.prefix.source_incoming_ra;
    n.source_return_sp=n.unequal.average.prefix.source_stack_entry;
    n.source_stop_pc=UINT32_C(0x80015588);
    *s=n;
    return 0;
}
