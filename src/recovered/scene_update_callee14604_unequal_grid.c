#include "scene_update_callee14604_unequal_grid.h"
#include <stdint.h>
static int16_t orig_signed_be(const uint8_t be[2]) {
    return (int16_t)(uint16_t)(((uint16_t)be[0]<<8)|be[1]);
}
int t64v_original_update_callee14604_unequal_grid(
        T64VOriginalUpdateCallee14604UnequalGrid *s) {
    T64VOriginalUpdateCallee14604UnequalGrid n;
    int16_t row;
    int32_t source_index;
    unsigned selector_index;
    uint16_t selector;
    uint32_t byte_offset;
    uint32_t next;
    if(!s)return -1;
    row=orig_signed_be(s->source_scene28_be2);
    source_index=(int32_t)orig_signed_be(s->source_scene6_be2)-1;
    if(row<0 || row>=4)return -1;
    selector=(uint16_t)(((uint16_t)s->selected.prefix.source_selector_800dea60_be2[0]<<8)|
                        s->selected.prefix.source_selector_800dea60_be2[1]);
    if(selector==1U)selector_index=0U;
    else if(selector==2U)selector_index=1U;
    else if(selector==4U)selector_index=2U;
    else if(selector==8U)selector_index=3U;
    else return -1;
    if(orig_signed_be(s->selected.prefix.source_scene_mode4_be2)>=2)return -1;
    /* Actual original scene+0x22 differs from source candidate+0x24. */
    if(orig_signed_be(s->source_scene22_be2)==
       orig_signed_be(s->selected.source_player32e_be2[selector_index]))return -1;
    n=*s;
    if(t64v_original_update_callee14604_selected(&n.selected)!=0 ||
       n.selected.source_stop_pc!=UINT32_C(0x800146B8))return -1;
    n.source_scene22_be2[0]=n.selected.source_scene24_be2[0];
    n.source_scene22_be2[1]=n.selected.source_scene24_be2[1];
    /* Source 0x146DC signed scene+0x28 row*4; source 0x146E0
     * signed scene+0x06 -> (value-1)&3; LBU scene+0x158.
     * Original 0x14704 BNEZL (<31) executes SB in delay slot;
     * otherwise original source0x1470C/10 stores wrapped zero. */
    byte_offset=(uint32_t)(unsigned)row*4U+((uint32_t)source_index&3U);
    next=(uint32_t)n.source_grid_0x158[byte_offset]+1U;
    if(next>=31U)next=0U;
    n.source_grid_0x158[byte_offset]=(uint8_t)next;
    n.source_cpu_v0_index_base=n.selected.prefix.source_scene_a0_address+byte_offset;
    n.source_grid_byte_address=n.source_cpu_v0_index_base+UINT32_C(0x158);
    n.source_grid_v1_result=next;
    n.source_stop_pc=UINT32_C(0x80014714);
    /* Original gameworker, RNG, grid table and downstream original
     * code are not part of this bounded source path. */
    *s=n;
    return 0;
}
