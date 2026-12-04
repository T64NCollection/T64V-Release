#include "scene_update_callee14604_average_equal.h"
#include <stdint.h>
static int16_t s16be(const uint8_t a[2]) {
    return (int16_t)(uint16_t)(((uint16_t)a[0]<<8)|a[1]);
}
int t64v_original_update_callee14604_average_equal(
        T64VOriginalUpdateCallee14604AverageEqual *s) {
    T64VOriginalUpdateCallee14604AverageEqual n;
    int32_t sum=0;
    int32_t q;
    unsigned i;
    if(!s || s->average.prefix.source_incoming_ra!=UINT32_C(0x80015588))
        return -1;
    for(i=0U;i<4U;i++) {
        if(s->average.source_player_status314[i]!=0U)
            sum+=(int32_t)s16be(s->average.source_player338_be2[i]);
    }
    q=sum/20;
    /* Source original BEQL taken ONLY if scene+0x22 signed16 equals
     * the quotient the original DIV/MFLO writes to scene+0x24. */
    if(s16be(s->source_scene22_be2)!=(int16_t)q)return -1;
    n=*s;
    if(t64v_original_update_callee14604_player_average(&n.average)!=0 ||
       n.average.source_stop_pc!=UINT32_C(0x800146B8))return -1;
    n.source_return_v0=(uint32_t)(int32_t)(int16_t)q;
    n.source_return_ra=n.average.prefix.source_incoming_ra;
    n.source_return_sp=n.average.prefix.source_stack_entry;
    n.source_stop_pc=UINT32_C(0x80015588);
    *s=n;
    return 0;
}
