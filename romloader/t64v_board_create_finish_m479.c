#include "t64v_board_create_finish_m479.h"
#include "t64v_audio_resource_m490.h"
#include "t64v_active_return_m497.h"
#include "t64v_multi_frame_m505.h"
#include "t64v_multi_winner_m506.h"
#include "t64v_result_countdown_m507.h"
#include "t64v_round_decision_m508.h"
#include "t64v_round_restart_m509.h"
#include "t64v_final_menu_m511.h"
#include "t64v_board_active_normal_internal.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene_update_callee14604_equal_return.h"
#include "../src/recovered/scene_update_callee14604_grid_word_commit.h"
#include "../src/recovered/scene_update_callee14604_average_equal.h"
#include "../src/recovered/scene_update_callee14604_rng_commit.h"
#include "../src/recovered/rng.h"
#include <string.h>
static int tables(T64VRom *rom,unsigned row,unsigned col,uint32_t ptrs[12],uint32_t words[32])
{
    uint8_t bytes[128];unsigned i;uint32_t address;int rc;
    if(row>=3U || col>=4U)return T64V_ROM_ERR_PARAM;
    rc=t64v_rom_read(rom,0x42910U,bytes,48U);
    if(rc)return rc;
    for(i=0;i<12U;i++)ptrs[i]=t64v_read_be32(bytes+4U*i);
    address=ptrs[row*4U+col];
    if(address<0x80000400U || address>0x8004E3B0U-128U || (address&3U))
        return T64V_ROM_ERR_REVISION;
    rc=t64v_rom_read(rom,address-0x7FFFF400U,bytes,sizeof(bytes));
    if(rc)return rc;
    for(i=0;i<32U;i++)words[i]=t64v_read_be32(bytes+4U*i);
    return 0;
}
/* Common return callers, keyed by the return path used below. */
enum { OBJECTIVE_RETURN = 10, HIGHSCORE_RETURN = 11, SINGLE_RETRY_RETURN = 12, SINGLE_EXIT_RETURN = 13, PAUSE_RETURN = 14 };
static const struct { uint32_t pc; int selector; } return_source[] = {
    {0x80015150U, 2}, {0x80015150U, 2}, /* wait, confirm */
    {0x800151B0U, 3}, {0x800151B0U, 3}, /* active, winner */
    {0x800153F4U, 4}, {0x800154A4U, 7}, {0x800154D4U, 8},
    {0x80015130U, 1}, {0x80015510U, 10}, {0x800151B0U, 3}, /* single end */
    [OBJECTIVE_RETURN] = {0x80015428U, 5},
    [HIGHSCORE_RETURN] = {0x800154ECU, 9},
    [SINGLE_RETRY_RETURN] = {0x80015510U, 10},
    [SINGLE_EXIT_RETURN] = {0x80015528U, 11},
    [PAUSE_RETURN] = {0x800151B0U, 3}
};
static int finish_common(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreatePrefixM471 *prefix,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *result,int confirmed)
{
    T64VOriginalUpdateCallee14604Prefix base={0};
    T64VBoardCreateFinishM479 out;
    uint8_t scene[360];unsigned count,i,j,index=0;int row,rc;
    int16_t candidate,previous;
    int32_t sum=0;uint32_t selector;
    if(!rom || !setup || !entry || !slot || !result)return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[]={
        {rom,sizeof(*rom)},{setup,sizeof(*setup)},{entry,sizeof(*entry)},
        {prefix,prefix?sizeof(*prefix):0},{slot,sizeof(*slot)},{result,sizeof(*result)},
        {rom->cache,rom->cache_size}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    count=setup->scene[5];
    if(setup->scene[4] || count<1U || count>4U ||
       entry->source_stop_pc!=0x80015580U ||
       entry->parent.source_selected_pc!=(prefix?0x80015104U:return_source[confirmed].pc) ||
       entry->source_parent_live_s0!=0x800DEA20U ||
       entry->source_handler_jal_saved_ra!=0x80020120U ||
       entry->source_parent_sp_after_alloc<24U ||
       entry->source_parent_sp_after_alloc>UINT32_MAX-40U ||
       (entry->source_parent_sp_after_alloc&7U) ||
       entry->source_handler_entry_sp!=entry->source_parent_sp_after_alloc+40U ||
       (prefix && (prefix->stop_pc!=0x80012AE4U || prefix->global_word!=0U ||
       prefix->board_frame_sp>UINT32_MAX-96U ||
       prefix->board_frame_sp+96U!=entry->source_parent_sp_after_alloc ||
       prefix->board_saved_ra!=0x8001510CU)) ||
       (!prefix && (t64v_read_be16(setup->scene+28)!=return_source[confirmed].selector ||
                    (confirmed!=PAUSE_RETURN && t64v_read_be16(setup->scene+70)!=(confirmed==7?1:confirmed?0:1)) ||
                    (confirmed>=4?0:confirmed>=2?(entry->parent.source_after_jal_register_a0&0x1000U)!=0:
                     !!(entry->parent.source_after_jal_register_a0&0x9000U)!=confirmed))) ||
       slot->index!=4U || slot->stop_pc!=0x80012DB4U || slot->active_ordinal!=count ||
       (confirmed==8?(!t64v_board_final_menu_scene(setup->scene) &&
                      !t64v_board_final_confirm_scene(setup->scene,0)):
       confirmed==7?(!t64v_board_restart_scene(setup->scene,0) &&
                      !t64v_board_objective_restart_scene(setup->scene,0)):
       confirmed==PAUSE_RETURN?(!(t64v_board_pause_scene(setup->scene) || t64v_board_multi_pause_scene(setup->scene)) &&
           !(t64v_board_pause_quit_tail(setup->scene,0) ||
         t64v_board_multi_pause_quit_tail(setup->scene,0))):
       confirmed==SINGLE_EXIT_RETURN?!t64v_board_single_exit_tail(setup->scene,0):
       confirmed==SINGLE_RETRY_RETURN?!t64v_board_single_retry_tail(setup->scene,0):
       confirmed==HIGHSCORE_RETURN?!t64v_board_highscore_tail(setup->scene,0):
       confirmed==OBJECTIVE_RETURN?!t64v_board_objective_scene(setup->scene,0):
       confirmed==9?!t64v_board_single_end_pending(setup->scene,0):
       confirmed>=5?!t64v_board_round_scene(setup->scene,entry->parent.source_selected_pc,0):
       confirmed==4?(!t64v_board_result_tail_scene(setup->scene,0) &&
                       !t64v_board_single_countdown_tail(setup->scene,0)):
       t64v_read_be16(setup->scene+30U)!=(confirmed==3?4:confirmed?3:2)) ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64U))return T64V_ROM_ERR_PARAM;
    memcpy(scene,setup->scene,sizeof(scene));out=*result;if(prefix)out.global_seed=prefix->global_seed;
    memcpy(base.source_scene_mode4_be2,scene+4,2);
    memcpy(base.source_selector_800dea60_be2,scene+64,2);
    base.source_scene_a0_address=0x800DEA20U;
    base.source_stack_entry=entry->source_parent_sp_after_alloc;
    base.source_incoming_ra=0x80015588U;
    for(i=0;i<4U;i++){
        uint32_t p=entry->parent.source_player_addresses[i];
        if(!p || (p&3U))return T64V_ROM_ERR_PARAM;
        for(j=0;j<i;j++)if(p==base.source_live_player_pointers4[j])return T64V_ROM_ERR_PARAM;
        base.source_live_player_pointers4[i]=p;
    }
    previous=t64v_read_be16(scene+34);row=t64v_read_be16(scene+40);
    if(count==1U){
        T64VOriginalUpdateCallee14604Selected selected={0};
        selector=(uint16_t)t64v_read_be16(scene+64);
        switch(selector){case 1:index=0;break;case 2:index=1;break;case 4:index=2;break;case 8:index=3;break;default:return T64V_ROM_ERR_PARAM;}
        selected.prefix=base;
        for(i=0;i<4U;i++)memcpy(selected.source_player32e_be2[i],slot->boards[i]+0x32E,2);
        candidate=t64v_read_be16(slot->boards[index]+0x32E);
        if(candidate==previous){
            T64VOriginalUpdateCallee14604EqualReturn q={0};q.selected=selected;
            memcpy(q.source_scene22_be2,scene+34,2);
            if(t64v_original_update_callee14604_equal_return(&q))return T64V_ROM_ERR_PARAM;
            memcpy(scene+36,q.selected.source_scene24_be2,2);out.return_v0=q.source_return_v0;out.branch=1;
        }else{
            T64VOriginalUpdateCallee14604GridWordCommit q={0};
            q.lookup.grid.selected=selected;
            memcpy(q.lookup.grid.source_scene22_be2,scene+34,2);
            memcpy(q.lookup.grid.source_scene28_be2,scene+40,2);
            memcpy(q.lookup.grid.source_scene6_be2,scene+6,2);
            memcpy(q.lookup.grid.source_grid_0x158,scene+0x158,16);
            rc=tables(rom,(unsigned)row,((uint32_t)t64v_read_be16(scene+6)-1U)&3U,
                q.lookup.source_owner_table_ptrs12,q.source_selected_table_words32);
            if(rc)return rc;
            if(t64v_original_update_callee14604_grid_word_commit(&q))return T64V_ROM_ERR_PARAM;
            memcpy(scene+34,q.lookup.grid.source_scene22_be2,2);
            memcpy(scene+36,q.lookup.grid.selected.source_scene24_be2,2);
            memcpy(scene+0x158,q.lookup.grid.source_grid_0x158,16);
            out.global_800dd554=q.source_global_800dd554;out.return_v0=q.source_return_v0;out.branch=2;
        }
    }else{
        T64VOriginalUpdateCallee14604PlayerAverage avg={0};avg.prefix=base;
        for(i=0;i<4U;i++){
            avg.source_player_status314[i]=slot->boards[i][0x314];
            memcpy(avg.source_player338_be2[i],slot->boards[i]+0x338,2);
            if(avg.source_player_status314[i])sum+=t64v_read_be16(slot->boards[i]+0x338);
        }
        candidate=(int16_t)(sum/20);
        if(candidate==previous){
            T64VOriginalUpdateCallee14604AverageEqual q={0};q.average=avg;
            memcpy(q.source_scene22_be2,scene+34,2);
            if(t64v_original_update_callee14604_average_equal(&q))return T64V_ROM_ERR_PARAM;
            memcpy(scene+36,q.average.source_scene24_be2,2);out.return_v0=q.source_return_v0;out.branch=3;
        }else{
            T64VOriginalUpdateCallee14604RngCommit q={0};uint32_t peek=out.global_seed;
            uint32_t ratio=((uint32_t)t64v_rng_next_u16(&peek)*93U)>>16;
            q.unequal.average=avg;q.source_rng_seed32=out.global_seed;
            memcpy(q.unequal.source_scene22_be2,scene+34,2);
            memcpy(q.source_scene28_be2,scene+40,2);
            rc=tables(rom,(unsigned)row,ratio/31U,q.source_owner_table_ptrs12,q.source_selected_table_words32);
            if(rc)return rc;
            if(t64v_original_update_callee14604_rng_commit(&q))return T64V_ROM_ERR_PARAM;
            memcpy(scene+34,q.unequal.source_scene22_be2,2);
            memcpy(scene+36,q.unequal.average.source_scene24_be2,2);
            out.global_seed=q.source_rng_seed32;out.global_800dd554=q.source_global_800dd554;
            out.return_v0=q.source_return_v0;out.branch=4;
        }
    }
    out.return_ra=entry->source_handler_jal_saved_ra;
    out.return_s0=entry->source_handler_saved_old_s0;
    out.return_sp=entry->source_handler_entry_sp;
    memcpy(setup->scene,scene,sizeof(scene));memcpy(entry->parent.source_scene_be64,scene,64);
    entry->source_stop_pc=out.return_ra;*result=out;return 0;
}

int t64v_rom_board_create_finish_m479(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreatePrefixM471 *prefix,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *result)
{
    if(!prefix)return T64V_ROM_ERR_PARAM;
    return finish_common(rom,setup,entry,prefix,slot,result,0);
}
int t64v_rom_board_wait_finish_m488(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,T64VBoardCreateFinishM479 *result)
{
    /* No startup prefix: seed and selected global are live in/out. */
    return finish_common(rom,setup,entry,NULL,slot,result,0);
}

int t64v_rom_board_silent_finish_m721(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VBoardConfirmM487 *confirm,
    const T64VAudioQueueReportM489 *queue,T64VBoardCreateFinishM479 *result)
{
    if(!rom || !setup || !entry || !slot || !confirm || !queue || !result)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {confirm,sizeof(*confirm)},{queue,sizeof(*queue)},{result,sizeof(*result)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(confirm->stop_pc!=0x8003278CU || confirm->mode_code>=0 ||
       queue->stop_pc!=0x80015580U || queue->return_sp!=entry->source_parent_sp_after_alloc ||
       t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24))return -1;
    return finish_common(rom,setup,entry,NULL,slot,result,1);
}

int t64v_rom_board_confirmed_finish_m491(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VAudioResourceReportM490 *load,
    T64VBoardCreateFinishM479 *result)
{
    if(!rom || !setup || !entry || !slot || !load || !result)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {load,sizeof(*load)},{result,sizeof(*result)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) ||
       load->stop_pc!=0x80015580U || load->branch!=1U ||
       load->call_sp!=entry->source_parent_sp_after_alloc ||
       load->call_a0 || load->call_a1 || load->call_a2 || load->call_ra ||
       load->saved_code>12U ||
       t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24))return -1;
    return finish_common(rom,setup,entry,NULL,slot,result,1);
}

int t64v_rom_active_return_m497(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VActiveSweepM496 *sweep,
    T64VBoardCreateFinishM479 *result)
{
    unsigned i,mask=0;
    if(!rom || !setup || !entry || !slot || !sweep || !result)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {sweep,sizeof(*sweep)},{result,sizeof(*result)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) ||
       sweep->stop_pc!=0x80015580U || sweep->branch!=4U ||
       sweep->completed_count!=1U || sweep->call_sp!=entry->source_parent_sp_after_alloc ||
       sweep->call_a0 || sweep->call_ra ||
       sweep->saved_flags!=entry->parent.source_after_jal_register_a0 ||
       t64v_read_be16(setup->scene+4)!=1 || t64v_read_be16(setup->scene+66) ||
       t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24))return -1;
    for(i=0;i<4;i++)if(slot->boards[i][0x314])mask|=1U<<i;
    if(mask!=sweep->completed_mask || mask!=(uint16_t)t64v_read_be16(setup->scene+64) ||
       !mask || (mask&(mask-1U)))return -1;
    return finish_common(rom,setup,entry,NULL,slot,result,2);
}

int t64v_rom_multi_return_m505(T64VRom *rom, T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry, const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep, const T64VMultiInteractionM504 *interaction,
    T64VBoardCreateFinishM479 *finish)
{
    if (!rom || !setup || !entry || !slot || !sweep || !interaction || !finish)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {rom, sizeof(*rom)}, {rom->cache, rom->cache_size}, {setup, sizeof(*setup)},
        {entry, sizeof(*entry)}, {slot, sizeof(*slot)}, {sweep, sizeof(*sweep)},
        {interaction, sizeof(*interaction)}, {finish, sizeof(*finish)}
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof(regions)/sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    unsigned players = (uint16_t)t64v_read_be16(setup->scene + 4);
    unsigned selected = (uint16_t)t64v_read_be16(setup->scene + 64);
    unsigned eliminated = (uint16_t)t64v_read_be16(setup->scene + 66);
    if (players < 2 || !t64v_board_normal_survivors(setup->scene) ||
        t64v_read_be16(setup->scene + 20) != t64v_read_be16(setup->scene + 24) ||
        interaction->stop_pc != 0x80015580U || interaction->branch != 1 ||
        interaction->call_sp != entry->source_parent_sp_after_alloc ||
        interaction->call_a0 || interaction->call_ra || sweep->stop_pc != 0x80014CC0U ||
        sweep->branch != 1 || sweep->completed_count != players ||
        sweep->completed_mask != selected || sweep->call_a0 != (selected ^ eliminated) ||
        sweep->call_sp != interaction->call_sp || sweep->call_ra != 0x80015220U ||
        sweep->saved_flags != entry->parent.source_after_jal_register_a0)
        return T64V_ROM_ERR_PARAM;
    unsigned active = 0;
    for (unsigned i = 0; i < 4; ++i) {
        if (slot->boards[i][0x314])
            active |= 1U << i;
    }
    if (active != selected)
        return T64V_ROM_ERR_PARAM;
    return finish_common(rom, setup, entry, NULL, slot, finish, 2);
}

int t64v_rom_multi_winner_return_m506(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VMultiWinnerM506 *winner,T64VBoardCreateFinishM479 *finish)
{
    if(!rom || !setup || !entry || !slot || !winner || !finish)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {winner,sizeof(*winner)},{finish,sizeof(*finish)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) ||
       !t64v_board_winner_pending(setup->scene,240) || winner->stop_pc!=0x80015580U ||
       winner->survivors!=((uint16_t)t64v_read_be16(setup->scene+64)^(uint16_t)t64v_read_be16(setup->scene+66)) ||
       winner->first_three_wins!=(uint16_t)t64v_read_be16(setup->scene+62) ||
       winner->resource_branch<1 || winner->resource_branch>3 || !(setup->event&0x100U))return -1;
    for(unsigned i=0;i<4;i++)if(t64v_read_be16(slot->boards[i]+0x324))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,3);
}

static int countdown_return(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish,int route)
{
    if(!rom || !setup || !entry || !slot || !sweep || !finish)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {sweep,sizeof(*sweep)},{finish,sizeof(*finish)}};
    int valid_scene = route == OBJECTIVE_RETURN ? t64v_board_objective_scene(setup->scene,0) :
        route == 1 ? t64v_board_single_countdown_tail(setup->scene,0) :
                     t64v_board_result_tail_scene(setup->scene,0);
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) || !valid_scene ||
       sweep->branch!=(route == OBJECTIVE_RETURN ? 9U : 5U) ||
       sweep->stop_pc!=0x80015580U || sweep->call_sp!=entry->source_parent_sp_after_alloc ||
       sweep->call_a0 || sweep->call_ra || sweep->saved_flags!=entry->parent.source_after_jal_register_a0 ||
       sweep->completed_mask!=(uint16_t)t64v_read_be16(setup->scene+64) ||
       sweep->completed_count!=(uint16_t)t64v_read_be16(setup->scene+4))return -1;
    for(unsigned i=0;i<4;i++)if(t64v_read_be16(slot->boards[i]+0x324))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,route == OBJECTIVE_RETURN ? OBJECTIVE_RETURN : 4);
}

int t64v_rom_objective_return_m522(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish)
{
    return countdown_return(rom,setup,entry,slot,sweep,finish,OBJECTIVE_RETURN);
}

int t64v_rom_result_return_m507(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish)
{
    return countdown_return(rom,setup,entry,slot,sweep,finish,0);
}
int t64v_rom_single_countdown_return_m521(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish)
{
    return countdown_return(rom,setup,entry,slot,sweep,finish,1);
}

int t64v_rom_round_return_m508(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish)
{
    if(!rom || !setup || !entry || !slot || !sweep || !finish)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {sweep,sizeof(*sweep)},{finish,sizeof(*finish)}};
    unsigned selected=entry->parent.source_selected_pc;
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) ||
       !t64v_board_round_scene(setup->scene,selected,0) ||
       sweep->branch!=(selected==0x800154A4U?6U:7U) ||
       sweep->stop_pc!=0x80015580U || sweep->call_sp!=entry->source_parent_sp_after_alloc ||
       sweep->call_a0 || sweep->call_ra || sweep->saved_flags!=entry->parent.source_after_jal_register_a0 ||
       sweep->completed_mask!=(uint16_t)t64v_read_be16(setup->scene+64) ||
       sweep->completed_count!=(uint16_t)t64v_read_be16(setup->scene+4))return -1;
    int max=0;
    for(unsigned i=0;i<4;i++){
        if(t64v_read_be16(slot->boards[i]+0x324))return -1;
        int wins=t64v_read_be16(slot->boards[i]+0x2fe);
        if(slot->boards[i][0x314] && wins>max)max=wins;
    }
    if(selected==0x800154A4U && t64v_read_be16(setup->scene+30)!=(max>=3?8:1))return -1;
    if(selected==0x800154D4U && setup->scene[0x149])return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,selected==0x800154A4U?5:6);
}

int t64v_rom_objective_restart_return_m522(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish)
{
    if (!setup || !t64v_board_objective_restart_scene(setup->scene,0)) return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,7);
}

int t64v_rom_round_restart_return_m509(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish)
{
    if(!setup || !entry || !slot || !finish || !t64v_board_restart_scene(setup->scene,0))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,7);
}

int t64v_rom_final_menu_return_m511(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish)
{
    if(!setup || !entry || !slot || !finish || (!t64v_board_final_menu_scene(setup->scene) &&
        !t64v_board_final_confirm_scene(setup->scene,0)))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,8);
}

int t64v_rom_single_end_return_m520(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish)
{
    if(!setup || !entry || !slot || !finish ||
       !t64v_board_single_end_pending(setup->scene,0) ||
       (entry->parent.source_after_jal_register_a0&0x1000U))return -1;
    unsigned mask=0;
    for(unsigned i=0;i<4;i++){
        if(t64v_read_be16(slot->boards[i]+0x324))return -1;
        if(slot->boards[i][0x314])mask|=1U<<i;
    }
    if(mask!=(uint16_t)t64v_read_be16(setup->scene+64))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,9);
}

int t64v_rom_highscore_return_m523(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish)
{
    if(!rom || !setup || !entry || !slot || !sweep || !finish)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {sweep,sizeof(*sweep)},{finish,sizeof(*finish)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) ||
       !t64v_board_highscore_tail(setup->scene,0) || sweep->branch!=10 ||
       sweep->stop_pc!=0x80015580U || sweep->call_sp!=entry->source_parent_sp_after_alloc ||
       sweep->call_a0 || sweep->call_ra || sweep->saved_flags!=entry->parent.source_after_jal_register_a0 ||
       sweep->completed_mask!=(uint16_t)t64v_read_be16(setup->scene+64) || sweep->completed_count!=1)return -1;
    for(unsigned i=0;i<4;i++)if(t64v_read_be16(slot->boards[i]+0x324))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,HIGHSCORE_RETURN);
}

int t64v_rom_single_retry_return_m525(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish)
{
    if(!setup || !entry || !slot || !finish ||
        !t64v_board_single_retry_tail(setup->scene,0))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,SINGLE_RETRY_RETURN);
}

int t64v_rom_single_exit_return_m526(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish)
{
    if(!setup || !entry || !slot || !finish ||
       !t64v_board_single_exit_tail(setup->scene,0))return -1;
    for(unsigned i=0;i<4;i++)if(slot->boards[i][0x315] || t64v_read_be16(slot->boards[i]+0x324))return -1;
    return finish_common(rom,setup,entry,NULL,slot,finish,SINGLE_EXIT_RETURN);
}

int t64v_rom_pause_return_m528(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish)
{
    return finish_common(rom,setup,entry,NULL,slot,finish,PAUSE_RETURN);
}
