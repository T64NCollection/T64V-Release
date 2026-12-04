#include "scene_update_callee14604_equal_return.h"
#include <stdint.h>
static int16_t src_s16(const uint8_t be[2]) {
    return (int16_t)(uint16_t)(((uint16_t)be[0]<<8)|be[1]);
}
int t64v_original_update_callee14604_equal_return(
        T64VOriginalUpdateCallee14604EqualReturn *s) {
    T64VOriginalUpdateCallee14604EqualReturn n;
    unsigned i;
    uint16_t selected_value=0U;
    if(!s || s->selected.prefix.source_incoming_ra!=UINT32_C(0x80015588))
        return -1;
    /* Only original BEQL taken path. Evaluate selected original
     * player +0x32E before copying; unsupported routes are rejected
     * without changing the caller's original source state. */
    switch((uint16_t)(((uint16_t)s->selected.prefix.source_selector_800dea60_be2[0]<<8)|
                      s->selected.prefix.source_selector_800dea60_be2[1])) {
        case 1:i=0U;break;
        case 2:i=1U;break;
        case 4:i=2U;break;
        case 8:i=3U;break;
        default:return -1;
    }
    selected_value=(uint16_t)(((uint16_t)s->selected.source_player32e_be2[i][0]<<8)|
                               s->selected.source_player32e_be2[i][1]);
    if(src_s16(s->source_scene22_be2)!=(int16_t)selected_value)return -1;
    n=*s;
    if(t64v_original_update_callee14604_selected(&n.selected)!=0 ||
       n.selected.source_stop_pc!=UINT32_C(0x800146B8))return -1;
    /* Genuine original MIPS 0x800146B8 LH v0,36(a1), 0x146BC
     * LH t7,34(a1), 0x146C0 BEQL t7,v0 taken ->0x147D4.
     * Source 0x146C4 LW RA,20(SP) *executes in BEQL delay slot*.
     * Source 0x147D4 SP+=24, 0x147D8 JR RA, 0x147DC NOP. */
    n.source_return_v0=(uint32_t)(int32_t)(int16_t)selected_value;
    n.source_return_ra=n.selected.prefix.source_incoming_ra;
    n.source_return_sp=n.selected.prefix.source_stack_entry;
    n.source_stop_pc=UINT32_C(0x80015588);
    *s=n;
    return 0;
}
