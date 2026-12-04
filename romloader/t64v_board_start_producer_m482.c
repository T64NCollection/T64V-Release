#include "t64v_board_start_producer_m482.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_board_active_normal_internal.h"
#include "../src/recovered/scene_dispatch_original_encode_producer.h"
#include <stdlib.h>
#include <string.h>
int t64v_original_board_start_producer_m482(
    const T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VBoardStartEventsM481 *events,
    T64VOriginalSceneDispatchComposed *producer,T64VBoardStartProducerM482 *out)
{
    unsigned i,j,k,index[4],used=0,visited=0;
    uint32_t current;
    T64VOriginalSceneDispatchComposed *n;
    T64VBoardStartProducerM482 result;
    int16_t phase;
    if(!setup || !entry || !slot || !events || !producer || !out)return -1;
    const T64VBoardBuffer r[]={{setup,sizeof(*setup)},{entry,sizeof(*entry)},
        {slot,sizeof(*slot)},{events,sizeof(*events)},{producer,sizeof(*producer)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])))return -1;
    phase=t64v_read_be16(setup->scene+20);
    int outer = t64v_board_outer_history(setup->scene,entry->parent.source_selected_pc) &&
        (t64v_board_postmatch_setup_scene(setup->scene)||t64v_board_main_mode_scene_m564(setup->scene));
    if(t64v_board_outer_history(setup->scene,entry->parent.source_selected_pc) && (t64v_board_join_start_scene(setup->scene,0) || t64v_board_single_start_scene(setup->scene,0))){
        if(entry->source_stop_pc!=0x800203D4U || events->stop_pc!=0x800203D4U ||
           events->old_mapping!=13 || events->new_mapping!=13)return -1;
    }else if(outer){
        if(entry->source_stop_pc != 0x800203D4U || events->stop_pc != entry->source_stop_pc ||
           events->new_mapping != 13 || events->old_mapping !=
           ((t64v_read_be16(setup->scene+18)==4 ||
             t64v_read_be16(setup->scene+18)==6 ||
             t64v_read_be16(setup->scene+18)==8 ||
             t64v_read_be16(setup->scene+18)==10) ? 13 : -1))return -1;
    }
    else if((phase!=5 && phase!=7 && phase!=9) ||
       entry->source_stop_pc!=0x800203D4U || events->stop_pc!=0x800203D4U ||
       (events->old_mapping!=-1 &&
        !(events->old_mapping==13 && t64v_read_be16(setup->scene+18)==phase+1)) ||
       events->new_mapping!=-1 ||
       (entry->parent.source_selected_pc!=0x80015104U && entry->parent.source_selected_pc!=0x80015130U &&
        entry->parent.source_selected_pc!=0x80015150U &&
        entry->parent.source_selected_pc!=0x800151B0U &&
        entry->parent.source_selected_pc!=0x800153F4U &&
        entry->parent.source_selected_pc!=0x80015428U && entry->parent.source_selected_pc!=0x800154ECU &&
        entry->parent.source_selected_pc!=0x800154A4U && entry->parent.source_selected_pc!=0x800154D4U && entry->parent.source_selected_pc!=0x80015510U && entry->parent.source_selected_pc!=0x80015528U) ||
       (entry->parent.source_selected_pc==0x80015528U && !t64v_board_single_exit_tail(setup->scene,1)) ||
       (entry->parent.source_selected_pc==0x80015510U && !t64v_board_final_menu_scene(setup->scene) &&
        !t64v_board_final_confirm_scene(setup->scene,1) &&
        !t64v_board_single_retry_tail(setup->scene,1)) ||
       (entry->parent.source_selected_pc==0x800154ECU && !t64v_board_highscore_tail(setup->scene,1)) ||
       (entry->parent.source_selected_pc==0x80015428U && !t64v_board_objective_scene(setup->scene,1)) ||
       (entry->parent.source_selected_pc==0x80015130U && !t64v_board_restart_scene(setup->scene,0) &&
        !t64v_board_objective_restart_scene(setup->scene,1)) ||
       ((entry->parent.source_selected_pc==0x800154A4U || entry->parent.source_selected_pc==0x800154D4U) &&
        !t64v_board_round_scene(setup->scene,entry->parent.source_selected_pc,1)) ||
       (entry->parent.source_selected_pc==0x800153F4U && !t64v_board_result_tail_scene(setup->scene,1) &&
        !t64v_board_single_countdown_tail(setup->scene,1)) ||
       (entry->parent.source_selected_pc==0x800151B0U &&
        !(t64v_board_pause_scene(setup->scene) || t64v_board_multi_pause_scene(setup->scene)) &&
        !(t64v_board_pause_quit_tail(setup->scene,1) ||
         t64v_board_multi_pause_quit_tail(setup->scene,1)) &&
        ((entry->parent.source_after_jal_register_a0&0x1000U) ||
         (!t64v_board_winner_pending(setup->scene,239) &&
          !t64v_board_single_end_pending(setup->scene,1) &&
         (t64v_read_be16(setup->scene+28)!=3 || t64v_read_be16(setup->scene+30)!=3 ||
         t64v_read_be16(setup->scene+70)!=0 || !t64v_board_normal_survivors(setup->scene) ||
         (entry->parent.source_after_jal_register_a0&0x1000U) ||
         t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24))))) ||
       (entry->parent.source_selected_pc==0x80015150U &&
        (t64v_read_be16(setup->scene+28)!=2 ||
         ((entry->parent.source_after_jal_register_a0&0x9000U)?
          (t64v_read_be16(setup->scene+30)!=3 || t64v_read_be16(setup->scene+70)!=0 ||
           t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24)):
          (t64v_read_be16(setup->scene+30)!=2 || t64v_read_be16(setup->scene+70)!=1)))))return -1;
    if(!entry->source_handler_caller_ra || (entry->source_handler_caller_ra&3U) ||
       entry->source_handler_caller_ra==0x800203D4U ||
       entry->source_handler_entry_sp<56U || (entry->source_handler_entry_sp&7U) ||
       entry->source_handler_entry_sp>UINT32_MAX-56U ||
       slot->stop_pc!=0x80012DB4U || slot->index!=4U ||
       slot->active_ordinal!=(uint32_t)t64v_read_be16(setup->scene+4) ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    const T64VOriginalSceneLinkedPrefix *g=&producer->linked;
    if(g->global_owner_address!=0x800DEBA8U || g->node_count!=5U ||
       g->callback_override_root || g->nodes[4].address!=0x800DEBB0U ||
       g->nodes[4].next || g->nodes[4].callback_override_next)return -1;
    for(i=0;i<4U;i++){
        const T64VOriginalSceneLinkedNode *v=&g->nodes[i];
        uint32_t a=v->address;
        if(a<0x80000000U || a>0x80800000U-4600U || (a&3U) ||
           (a<0x800DEBC0U && a+4600U>0x800DE800U) ||
           v->callback_override_next || !v->next ||
           !((v->argument0==a+16U && v->argument1==a+2308U) ||
             (v->argument1==a+16U && v->argument0==a+2308U)))return -1;
        for(j=0;j<i;j++){
            uint32_t b=g->nodes[j].address;
            if(a<b+4600U && b<a+4600U)return -1;
        }
        for(j=0;j<4U;j++)if(entry->parent.source_player_addresses[j]==v->argument0)break;
        if(j==4U || (used&(1U<<j)))return -1;
        index[i]=j;used|=1U<<j;
    }
    current=g->owner_root;
    for(i=0;i<4U;i++){
        for(j=0;j<4U;j++)if(g->nodes[j].address==current)break;
        if(j==4U || (visited&(1U<<j)))return -1;
        visited|=1U<<j;current=g->nodes[j].next;
    }
    if(current!=g->nodes[4].address)return -1;
    /* Stage on heap rather than add another large graph to the Vita stack.
     * Existing encoder internally stages one combined object. */
    n=malloc(sizeof(*n));if(!n)return -1;*n=*producer;
    for(k=0;k<90U;k++)n->scene_output[k]=t64v_read_be32(setup->scene+4U*k);
    for(i=0;i<4U;i++)for(k=0;k<573U;k++)
        n->node_output[i][k]=t64v_read_be32(slot->boards[index[i]]+4U*k);
    if(t64v_original_scene_dispatch_encode_producer(n)){
        free(n);return -1;
    }
    result.stop_pc=entry->source_handler_caller_ra;
    result.return_sp=entry->source_handler_entry_sp+56U;
    result.encoded_boards=4;result.encoded_scene_bytes=360;
    *producer=*n;free(n);*out=result;entry->source_stop_pc=result.stop_pc;
    return 0;
}
