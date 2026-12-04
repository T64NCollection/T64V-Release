#include "t64v_board_next_worker_m485.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_board_active_normal_internal.h"
#include "../src/recovered/scene_data_word_transform.h"
#include "../src/recovered/scene_dispatch_actual_callback.h"
#include "../src/recovered/scene_dispatch_jump_table.h"
#include "../src/recovered/scene_input_aggregate.h"
#include "../src/recovered/scene_prepare_pattern.h"
#include <stdlib.h>
#include <string.h>
int t64v_rom_board_next_worker_m485(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardStartProducerM482 *prior,
    T64VOriginalSceneDispatchComposed *frame,T64VBoardNextWorkerM485 *out)
{
    T64VOriginalSetupStateM468 s;
    T64VOriginalUpdateHandlerEntry e;
    T64VOriginalSceneDispatchComposed *n;
    T64VOriginalSceneInputAggregate aggregate;
    T64VOriginalSceneJumpTable dispatch={0};
    T64VBoardNextWorkerM485 r;
    uint8_t table[72],update[48];
    uint32_t a,cur,visited=0,used=0,target;
    unsigned i,j,k,map[4];
    int16_t phase;
    int rc=-1;
    if(!rom || !setup || !entry || !slot || !prior || !frame || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{setup,sizeof(*setup)},
       {entry,sizeof(*entry)},{slot,sizeof(*slot)},{prior,sizeof(*prior)},
       {frame,sizeof(*frame)},{out,sizeof(*out)},{rom->cache,rom->cache_size}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    if(entry->source_stop_pc!=prior->stop_pc || prior->stop_pc!=entry->source_handler_caller_ra ||
       entry->source_handler_entry_sp>UINT32_MAX-56U ||
       prior->return_sp!=entry->source_handler_entry_sp+56U ||
       prior->encoded_boards!=4 || prior->encoded_scene_bytes!=360 ||
       slot->index!=4 || slot->stop_pc!=0x80012DB4U)return -1;
    const T64VOriginalSceneLinkedPrefix *g=&frame->linked;
    if(g->global_owner_address!=0x800DEBA8U || g->node_count!=5 ||
       g->callback_override_root || g->nodes[4].address!=0x800DEBB0U ||
       g->nodes[4].next || g->nodes[4].callback_override_next)return -1;
    for(i=0;i<4;i++){
        const T64VOriginalSceneLinkedNode *v=&g->nodes[i];a=v->address;
        if(a<0x80000000U || a>0x80800000U-4600U || (a&3U) ||
           (a<0x800DEBC0U && a+4600U>0x800DE800U) ||
           v->callback_override_next || !v->next ||
           !((v->argument0==a+16U && v->argument1==a+2308U) ||
             (v->argument1==a+16U && v->argument0==a+2308U)))return -1;
        for(j=0;j<i;j++){uint32_t b=g->nodes[j].address;if(a<b+4600U && b<a+4600U)return -1;}
        for(j=0;j<4;j++)if(entry->parent.source_player_addresses[j]==v->argument0)break;
        if(j==4 || (used&(1U<<j)))return -1;
        map[i]=j;used|=1U<<j;
    }
    cur=g->owner_root;
    for(i=0;i<4;i++){
        for(j=0;j<4;j++)if(g->nodes[j].address==cur)break;
        if(j==4 || (visited&(1U<<j)))return -1;
        visited|=1U<<j;cur=g->nodes[j].next;
    }
    if(cur!=g->nodes[4].address)return -1;
    n=malloc(sizeof(*n));if(!n)return -1;*n=*frame;s=*setup;e=*entry;
    if(t64v_original_scene_data_word_transform(n->scene_output,n->scene_input,360,90))goto done;
    if(t64v_original_scene_dispatch_linked_prefix(&n->linked))goto done;
    for(i=0;i<4;i++)
        if(t64v_original_scene_data_word_transform(n->node_output[i],n->node_input[i],2292,573))goto done;
    /* Original event/history transfer and actual byte-clear callback. */
    n->state.event_word=s.event;n->state.callback_override=0;
    if(t64v_original_scene_callback_clear_bytes(n->scene_output,90))goto done;
    for(i=0;i<90;i++)t64v_write_be32(s.scene+4*i,n->scene_output[i]);
    n->state.scene_previous=t64v_read_be16(s.scene+18);
    n->state.scene_current=t64v_read_be16(s.scene+20);
    n->state.scene_next=t64v_read_be16(s.scene+22);
    n->state.supplemental_previous=t64v_read_be16(s.scene+68);
    n->state.supplemental_current=t64v_read_be16(s.scene+70);
    phase=n->state.scene_current;
    int exiting=entry->parent.source_selected_pc==0x80015510U &&
        t64v_board_final_confirm_scene(s.scene,1) && s.scene[0x149]==1;

    int single_exiting=entry->parent.source_selected_pc==0x80015528U &&
        t64v_board_single_exit_tail(s.scene,1) && t64v_read_be16(s.scene+20)!=t64v_read_be16(s.scene+24);
    int pause_exiting=entry->parent.source_selected_pc==0x800151B0U &&
        (t64v_board_pause_quit_tail(s.scene,1) ||
         t64v_board_multi_pause_quit_tail(s.scene,1));
    int queued_phase = n->state.scene_next;
    int outer = t64v_board_outer_history(s.scene,entry->parent.source_selected_pc) &&
        (t64v_board_postmatch_setup_scene(s.scene)||t64v_board_main_mode_scene_m564(s.scene));
    int joining=t64v_board_outer_history(s.scene,entry->parent.source_selected_pc) &&
        (t64v_board_join_start_scene(s.scene,0) || t64v_board_single_start_scene(s.scene,0));
    if(!exiting && !single_exiting && !pause_exiting && !outer && !joining && ((phase!=5 && phase!=7 && phase!=9) || n->state.scene_next!=phase ||
       !((entry->parent.source_selected_pc==0x80015510U && (t64v_board_final_menu_scene(s.scene) || t64v_board_final_confirm_scene(s.scene,1) || t64v_board_single_retry_tail(s.scene,1))) ||
         (entry->parent.source_selected_pc==0x80015528U && t64v_board_single_exit_tail(s.scene,1)) ||
         (t64v_board_round_scene(s.scene,entry->parent.source_selected_pc,1)) ||
         (entry->parent.source_selected_pc==0x800154ECU && t64v_board_highscore_tail(s.scene,1)) ||
         (entry->parent.source_selected_pc==0x80015428U && t64v_board_objective_scene(s.scene,1)) ||
         (entry->parent.source_selected_pc==0x800153F4U && (t64v_board_result_tail_scene(s.scene,1) || t64v_board_single_countdown_tail(s.scene,1))) ||
         (entry->parent.source_selected_pc==0x800151B0U && (t64v_board_pause_scene(s.scene) || t64v_board_multi_pause_scene(s.scene))) ||
         (entry->parent.source_selected_pc==0x800151B0U &&
           !(entry->parent.source_after_jal_register_a0&0x1000U) && (t64v_board_winner_pending(s.scene,239) || t64v_board_single_end_pending(s.scene,1))) ||
         (t64v_read_be16(s.scene+30)==2 && t64v_read_be16(s.scene+70)==1) ||
         (t64v_read_be16(s.scene+30)==3 && t64v_read_be16(s.scene+70)==0 &&
          ((entry->parent.source_selected_pc==0x80015150U &&
           (entry->parent.source_after_jal_register_a0&0x9000U)) ||
           (entry->parent.source_selected_pc==0x800151B0U &&
            !(entry->parent.source_after_jal_register_a0&0x1000U) &&
            t64v_board_normal_survivors(s.scene) &&
            t64v_read_be16(s.scene+28)==3)))) ||
       t64v_read_be16(s.scene+4)!=(int16_t)slot->active_ordinal))goto done;
    target=t64v_read_be16(s.scene+30)==11?0x80015528U:
        t64v_read_be16(s.scene+30)==5?0x80015428U:
        t64v_read_be16(s.scene+30)==9?0x800154ECU:
        t64v_read_be16(s.scene+30)==0?0x80015104U:
        t64v_read_be16(s.scene+30)==1?0x80015130U:
        t64v_read_be16(s.scene+30)==8?0x800154D4U:
        t64v_read_be16(s.scene+30)==10?0x80015510U:
        t64v_read_be16(s.scene+30)==7?0x800154A4U:
        t64v_read_be16(s.scene+30)==4?0x800153F4U:
        t64v_read_be16(s.scene+30)==3?0x800151B0U:0x80015150U;
    if(t64v_original_scene_dispatch_prelude(&n->state))goto done;
    s.event=n->state.event_word;r.event_history=n->state.previous_event_word;
    t64v_write_be16(s.scene+18,n->state.scene_previous);
    t64v_write_be16(s.scene+20,n->state.scene_current);
    t64v_write_be16(s.scene+22,n->state.scene_next);
    t64v_write_be16(s.scene+68,n->state.supplemental_previous);
    t64v_write_be16(s.scene+70,n->state.supplemental_current);
    if(t64v_original_scene_input_aggregate(s.input,&aggregate))goto done;
    r.flags_or=aggregate.flags_or;r.counters_sum=aggregate.counters_sum;
    if(t64v_rom_read(rom,0x4BD74U,table,sizeof(table)) ||
       t64v_rom_read(rom,0x4BBF4U,update,sizeof(update)))goto done;
    dispatch.current_scene=(uint16_t)n->state.scene_current;
    for(i=0;i<18;i++)dispatch.source_targets[i]=t64v_read_be32(table+4*i);
    if(t64v_original_scene_dispatch_jump_table(&dispatch))goto done;
    if(exiting || single_exiting || pause_exiting || outer){
        /* Stop at actual outer scene dispatch, before its body. No
         * UPDATE parent frame or controller-copy call exists here. */
        uint32_t next_pc = queued_phase == 4 ? 0x8001FA70U : 0x8001FD18U;
        if(dispatch.selected_pc!=next_pc || n->state.scene_current!=queued_phase ||
           t64v_read_be16(s.scene+4)!=(int16_t)slot->active_ordinal)goto done;
        r.dispatch_token=dispatch.dispatch_token;r.stop_pc=dispatch.selected_pc;
        memcpy(e.parent.source_scene_be64,s.scene,64);
        memcpy(e.parent.controller.controller_input64,s.input,64);
        for(i=0;i<4;i++)if((uint16_t)n->node_output[i][0x310/4]!=(uint16_t)map[i])goto done;
        for(i=0;i<4;i++){
            j=map[i];
            for(k=0;k<573;k++)t64v_write_be32(slot->boards[j]+4*k,n->node_output[i][k]);
        }
        for(i=0;i<90;i++)n->scene_output[i]=t64v_read_be32(s.scene+4*i);
        e.source_stop_pc=r.stop_pc;*setup=s;*entry=e;*frame=*n;*out=r;rc=0;
        goto done;
    }
    if(dispatch.selected_pc!=0x800200E8U)goto done;
    /* 800200EC tests the newly latched active scene, not the pre-dispatch
     * phase: the first 10->9 Bio worker also writes the owner mask. */
    r.dispatch_token=n->state.scene_current==9?(uint32_t)(int32_t)t64v_read_be16(s.scene+64):dispatch.dispatch_token;
    for(i=0;i<12;i++)e.parent.source_table_targets12[i]=t64v_read_be32(update+4*i);
    if(t64v_original_scene_prepare_pattern(s.prepare_control,s.prepare_masks,s.prepare_output))goto done;
    memcpy(e.parent.source_scene_be64,s.scene,64);
    memcpy(e.parent.controller.controller_input64,s.input,64);
    for(i=0;i<4;i++){
        j=map[i];
        if((uint16_t)n->node_output[i][0x310/4]!=(uint16_t)j)goto done;
        e.parent.controller.player_status4[j]=(uint8_t)(n->node_output[i][0x314/4]>>24);
        t64v_write_be32(e.parent.controller.player_words_be4[j],n->node_output[i][0x320/4]);
    }
    if(t64v_original_update_handler_entry(&e) || e.source_stop_pc!=target)goto done;
    memcpy(s.scene,e.parent.source_scene_be64,64);
    for(i=0;i<4;i++){
        j=map[i];n->node_output[i][0x320/4]=t64v_read_be32(e.parent.controller.player_words_be4[j]);
        for(k=0;k<573;k++)t64v_write_be32(slot->boards[j]+4*k,n->node_output[i][k]);
    }
    for(i=0;i<90;i++)n->scene_output[i]=t64v_read_be32(s.scene+4*i);
    r.stop_pc=e.source_stop_pc;*setup=s;*entry=e;*frame=*n;*out=r;rc=0;
done:
    free(n);return rc;
}
