#include "scene_update_callee14604_player_average.h"
#include <stdint.h>
static int16_t owner_s16(const uint8_t v[2]) {
    return (int16_t)(uint16_t)(((uint16_t)v[0]<<8)|v[1]);
}
int t64v_original_update_callee14604_player_average(
        T64VOriginalUpdateCallee14604PlayerAverage *s) {
    T64VOriginalUpdateCallee14604PlayerAverage n;
    int32_t sum=0;
    int32_t quotient;
    unsigned i,j;
    if(!s || owner_s16(s->prefix.source_scene_mode4_be2)<2)return -1;
    /* Actual N64 source LW four global per-player pointers and
     * conditionally LH player+0x338. Unsupported invalid original
     * pointers are rejected atomically instead of dereferenced. */
    for(i=0U;i<4U;i++) {
        uint32_t p=s->prefix.source_live_player_pointers4[i];
        if(!p || (p&3U)!=0U)return -1;
        for(j=0U;j<i;j++)
            if(p==s->prefix.source_live_player_pointers4[j])return -1;
    }
    n=*s;
    if(t64v_original_update_callee14604_prefix(&n.prefix)!=0 ||
       n.prefix.source_next_pc!=UINT32_C(0x8001463C))return -1;
    for(i=0U;i<4U;i++) {
        if(n.source_player_status314[i]!=0U)
            sum+=(int32_t)owner_s16(n.source_player338_be2[i]);
    }
    /* Original MIPS signed DIV v1,20 and MFLO; quotient truncates
     * towards zero. Bounds four signed16 source words, so no overrun. */
    quotient=sum/20;
    n.source_scene24_be2[0]=(uint8_t)((uint16_t)quotient>>8);
    n.source_scene24_be2[1]=(uint8_t)(uint16_t)quotient;
    n.source_cpu_sum_v1=(uint32_t)sum;
    n.source_cpu_last_v0=n.prefix.source_live_player_pointers4[3];
    n.source_stop_pc=UINT32_C(0x800146B8);
    *s=n;
    return 0;
}
