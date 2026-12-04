#include "scene_update_callee14604_average_unequal.h"
#include <stdint.h>
static int16_t n64_s16(const uint8_t be[2]) {
    return (int16_t)(uint16_t)(((uint16_t)be[0]<<8)|be[1]);
}
int t64v_original_update_callee14604_average_unequal(
        T64VOriginalUpdateCallee14604AverageUnequal *s) {
    T64VOriginalUpdateCallee14604AverageUnequal n;
    int32_t sum=0;
    int32_t quotient;
    unsigned i;
    if(!s || n64_s16(s->average.prefix.source_scene_mode4_be2)<2)
        return -1;
    for(i=0U;i<4U;i++) {
        if(s->average.source_player_status314[i]!=0U)
            sum+=(int32_t)n64_s16(s->average.source_player338_be2[i]);
    }
    quotient=sum/20;
    if(n64_s16(s->source_scene22_be2)==(int16_t)quotient)
        return -1; /* Original equal path is handled separately M106. */
    n=*s;
    if(t64v_original_update_callee14604_player_average(&n.average)!=0 ||
       n.average.source_stop_pc!=UINT32_C(0x800146B8))return -1;
    /* Original LH scene+0x24; LH scene+0x22; original BEQL not
     * taken annuls 0x146C4 LW RA, so original RA still nested.
     * Source 0x146CC SH new signed quotient into scene+0x22,
     * signed mode+4 >=2 makes BEQZ at0x146D4 taken after NOP. */
    n.source_scene22_be2[0]=n.average.source_scene24_be2[0];
    n.source_scene22_be2[1]=n.average.source_scene24_be2[1];
    n.source_cpu_v0_after_branch=(uint32_t)(int32_t)(int16_t)quotient;
    n.source_cpu_v1_sum=(uint32_t)sum;
    n.source_stop_pc=UINT32_C(0x80014740);
    *s=n;
    return 0;
}
