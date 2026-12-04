#include "t64v_effect_menu_boundary_m958.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_rom_reader.h"
static int setup_phase(uint32_t p){return p==6||p==8||p==10;}
int t64v_effect_menu_boundary_m958(const T64VEffectMenuBoundaryM958 *b,uint32_t *out)
{
    if(!b||!out||!t64v_board_buffers_disjoint((const T64VBoardBuffer[]){
        {b,sizeof *b},{out,sizeof *out}},2))return T64V_ROM_ERR_PARAM;
    if(b->completed>1||b->muted>1||
       ((b->before_current|b->after_current|b->before_history|
         b->after_history|b->filtered_event)&~UINT32_C(0x7fff)))
        return T64V_ROM_ERR_PARAM;
    uint32_t mask=0;
    if(!b->completed||b->muted||b->before_pause||b->after_pause)goto done;
    if(b->before_state==1&&b->after_state==1&&
       !b->before_pc&&!b->after_pc&&b->before_phase==b->after_phase&&
       b->dispatched_scene==(int32_t)b->before_phase&&
       (b->before_phase==3||b->before_phase==4||setup_phase(b->before_phase))){
        /* M603 consumes old current into history, then filters the new
         * producer word. No second consume at the end of this route. */
        if(b->from_pc||b->next_pc||b->filtered_event||
           b->after_history!=b->before_current||
           (b->after_current&b->after_history))return T64V_ROM_ERR_PARAM;
        mask=b->after_current&(b->before_phase==3?0x20U:0xc00U);
    }else if(b->before_state==4&&b->after_state==4&&
             !b->before_pc&&!b->after_pc&&b->before_phase==3&&
             (b->after_phase==3||b->after_phase==4)&&b->dispatched_scene==3){
        /* M712 dispatches an already consumed state, then consumes the
         * just-filtered output before returning. Do not read stale
         * current bits or old history as a new cue. */
        if(b->from_pc||b->next_pc||b->filtered_event||b->before_current||
           b->after_current||(b->after_history&b->before_history))
            return T64V_ROM_ERR_PARAM;
        mask=b->after_history&0x20U;
    }else if(b->before_state==3&&b->after_state==3&&
       ((b->before_pc==0x8001fa70U&&b->before_phase==4&&
         ((b->after_pc==0x8001fa70U&&b->after_phase==4)||
          (b->after_pc==0x8001fd18U&&setup_phase(b->after_phase))))||
        (b->before_pc==0x8001fd18U&&setup_phase(b->before_phase)&&
         b->after_pc==b->before_pc&&b->after_phase==b->before_phase))){
        /* M611's committed report and post-consume history agree. Board
         * creation/READY, pause, and result callbacks are not menus. */
        if(b->from_pc!=b->before_pc||b->next_pc!=b->after_pc||
           b->before_current||b->after_current||
           b->after_history!=b->filtered_event||
           (b->filtered_event&b->before_history))return T64V_ROM_ERR_PARAM;
        mask=b->filtered_event&0xc00U;
    }
done:
    *out=mask;return T64V_ROM_OK;
}
