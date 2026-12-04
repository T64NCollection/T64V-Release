#include "t64v_board_start_tail_m480.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_board_active_normal_internal.h"
#include "../src/recovered/scene_input_clear.h"
#include <string.h>
void t64v_original_dispatch_event_gate(T64VOriginalSetupStateM468 *state,
    T64VBoardStartTailM480 *tail)
{
    /* Common tail 202D8..20310. Scene+0x148 is original EB68. */
    if (t64v_read_be16(state->scene + 22) != t64v_read_be16(state->scene + 20))
        state->scene[0x148] = 0;
    uint16_t timer = (uint16_t)t64v_read_be16(state->scene + 8);
    t64v_write_be16(state->scene + 8, (int16_t)(uint16_t)(timer - 1U));
    /* The branch delay stores the filtered event even when it is zero. */
    state->event &= ~tail->event_filter;
    tail->event_after = state->event;
    tail->event_a3 = state->event;
    tail->event_v1 = 0;
    tail->event_a0 = 0x800DEB98U;
    tail->stop_pc = state->event ? 0x80020330U : 0x80020384U;
}

int t64v_original_board_start_tail_m480(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateFinishM479 *finish,T64VBoardStartTailM480 *tail)
{
    T64VOriginalSetupStateM468 n;
    T64VBoardStartTailM480 out;
    int16_t current,desired;
    if(!setup || !entry || !finish || !tail)return -1;
    const T64VBoardBuffer r[]={{setup,sizeof(*setup)},{entry,sizeof(*entry)},
        {finish,sizeof(*finish)},{tail,sizeof(*tail)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])))return -1;
    current=t64v_read_be16(setup->scene+20);
    desired=t64v_read_be16(setup->scene+24);
    if(entry->source_stop_pc!=0x80020120U || (entry->parent.source_selected_pc!=0x80015104U && entry->parent.source_selected_pc!=0x80015130U &&
        entry->parent.source_selected_pc!=0x80015150U &&
        entry->parent.source_selected_pc!=0x800151B0U &&
        entry->parent.source_selected_pc!=0x800153F4U &&
        entry->parent.source_selected_pc!=0x80015428U && entry->parent.source_selected_pc!=0x800154ECU &&
        entry->parent.source_selected_pc!=0x800154A4U && entry->parent.source_selected_pc!=0x800154D4U && entry->parent.source_selected_pc!=0x80015510U && entry->parent.source_selected_pc!=0x80015528U) ||
       (entry->parent.source_selected_pc==0x80015528U && !t64v_board_single_exit_tail(setup->scene,0)) ||
       (entry->parent.source_selected_pc==0x80015510U && !t64v_board_final_menu_scene(setup->scene) &&
        !t64v_board_final_confirm_scene(setup->scene,0) &&
        !t64v_board_single_retry_tail(setup->scene,0)) ||
       (entry->parent.source_selected_pc==0x800154ECU && !t64v_board_highscore_tail(setup->scene,0)) ||
       (entry->parent.source_selected_pc==0x80015428U && !t64v_board_objective_scene(setup->scene,0)) ||
       (entry->parent.source_selected_pc==0x80015130U && !t64v_board_restart_scene(setup->scene,0) &&
        !t64v_board_objective_restart_scene(setup->scene,0)) ||
       ((entry->parent.source_selected_pc==0x800154A4U || entry->parent.source_selected_pc==0x800154D4U) &&
        !t64v_board_round_scene(setup->scene,entry->parent.source_selected_pc,0)) ||
       (entry->parent.source_selected_pc==0x800153F4U && !t64v_board_result_tail_scene(setup->scene,0) &&
        !t64v_board_single_countdown_tail(setup->scene,0)) ||
       (entry->parent.source_selected_pc==0x800151B0U &&
        !(t64v_board_pause_scene(setup->scene) || t64v_board_multi_pause_scene(setup->scene)) &&
        !(t64v_board_pause_quit_tail(setup->scene,0) ||
         t64v_board_multi_pause_quit_tail(setup->scene,0)) &&
        ((entry->parent.source_after_jal_register_a0&0x1000U) ||
         (!t64v_board_winner_pending(setup->scene,240) &&
          !t64v_board_single_end_pending(setup->scene,0) &&
         (t64v_read_be16(setup->scene+28)!=3 || t64v_read_be16(setup->scene+30)!=3 ||
         t64v_read_be16(setup->scene+70)!=0 || !t64v_board_normal_survivors(setup->scene) ||
         (entry->parent.source_after_jal_register_a0&0x1000U) ||
         t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24))))) ||
       (entry->parent.source_selected_pc==0x80015150U &&
        (t64v_read_be16(setup->scene+28)!=2 ||
         ((entry->parent.source_after_jal_register_a0&0x9000U)?
          (t64v_read_be16(setup->scene+30)!=3 || t64v_read_be16(setup->scene+70)!=0 ||
           t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24)):
          (t64v_read_be16(setup->scene+30)!=2 || t64v_read_be16(setup->scene+70)!=1)))) ||
       finish->return_ra!=0x80020120U || finish->return_sp!=entry->source_handler_entry_sp ||
       finish->return_s0!=entry->source_handler_saved_old_s0 ||
       finish->branch<1U || finish->branch>4U ||
       (current!=5 && current!=7 && current!=9) ||
       (entry->parent.source_selected_pc==0x80015104U &&
        (t64v_read_be16(setup->scene+30)!=2 || t64v_read_be16(setup->scene+70)!=1)) ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    n=*setup;out=*tail;out.transition_calls=0;
    /* Real handler reloads both fields after UPDATE. JAL delay slot
     * writes queued phase before original four-controller clear. */
    if(current!=desired){
        t64v_write_be16(n.scene+26,current);
        t64v_write_be16(n.scene+22,desired);
        if(t64v_original_four_slot_input_clear(n.input,15U))return -1;
        out.transition_calls=1U;
    }
    t64v_original_dispatch_event_gate(&n,&out);
    *setup=n;
    memcpy(entry->parent.source_scene_be64,n.scene,64);
    memcpy(entry->parent.controller.controller_input64,n.input,64);
    entry->source_stop_pc=out.stop_pc;*tail=out;
    return 0;
}
