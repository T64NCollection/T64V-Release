#include "t64v_board_selector3_m492.h"
#include "t64v_board_active_normal_internal.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_board_prelude_rom.h"
#include "../src/recovered/scene_update_leaf_ops.h"
#include <string.h>
#include <stdlib.h>
static int begin(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardNextWorkerM485 *worker,
    T64VBoardSelector3M492 *out,int result)
{
    T64VBoardSelector3M492 r={0};
    T64VOriginalSetupStateM468 s;
    T64VBoardCreateSlotM472 *q;
    T64VOriginalSceneUpdateLeafState leaf={0};
    unsigned i,j,count=0,first=4;
    int16_t phase,submode;uint32_t sp;
    int rc=0;
    if(!rom || !setup || !entry || !slot || !worker || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {worker,sizeof(*worker)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    phase=t64v_read_be16(setup->scene+20);submode=t64v_read_be16(setup->scene+70);
    sp=entry->source_parent_sp_after_alloc;
    if((phase!=5 && phase!=7 && phase!=9) || submode<0 || submode>4 ||
       (!result && entry->source_stop_pc!=0x800151B0U) || worker->stop_pc!=entry->source_stop_pc ||
       entry->parent.source_selected_pc!=entry->source_stop_pc ||
       entry->source_parent_live_s0!=0x800DEA20U ||
       entry->parent.source_after_jal_register_a0!=entry->parent.controller.source_return_v1 ||
       (result?(entry->source_stop_pc==0x800151B0U ||
       !t64v_board_sweep_scene(setup->scene,entry->source_stop_pc,entry->parent.source_after_jal_register_a0)):
       (t64v_read_be16(setup->scene+28)!=3 || t64v_read_be16(setup->scene+30)!=3)) ||
       sp<88U || (sp&7U) || sp>UINT32_MAX-40U ||
       entry->source_handler_entry_sp!=sp+40U ||
       slot->index!=4 || slot->stop_pc!=0x80012DB4U ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    for(i=0;i<4;i++){
        uint32_t a=entry->parent.source_player_addresses[i];
        if(a<0x80000000U || a>0x80800000U-2304U || (a&3U) ||
           t64v_read_be16(slot->boards[i]+0x312)!=(int16_t)i ||
           slot->boards[i][0x314]!=entry->parent.controller.player_status4[i] ||
           memcmp(slot->boards[i]+0x320,entry->parent.controller.player_words_be4[i],4))return -1;
        for(j=0;j<i;j++){uint32_t b=entry->parent.source_player_addresses[j];if(a<b+2304U && b<a+2304U)return -1;}
        if(slot->boards[i][0x314]){if(first==4)first=i;count++;}
        memcpy(leaf.player_pair32a32b[i],slot->boards[i]+0x32a,2);
    }
    if(!count || count!=slot->active_ordinal || (int)count!=t64v_read_be16(setup->scene+4))return -1;
    q=malloc(sizeof(*q));if(!q)return -1;*q=*slot;s=*setup;
    if(!result){
        if(t64v_original_update_copy32a32b(&leaf)){free(q);return -1;}
        for(i=0;i<4;i++)q->boards[i][0x32b]=leaf.player_pair32a32b[i][1];
    }
    r.saved_flags=entry->parent.source_after_jal_register_a0;
    r.active_index=UINT32_MAX;r.sp=sp;r.s0=0x800DEA20U;r.a0=r.saved_flags;
    if(!result && submode){
        r.branch=1;r.stop_pc=0x80013E0CU;r.ra=0x800151D0U;
    }else if(!result && (r.saved_flags&0x1000U)){
        r.branch=2;
        for(i=0;i<4;i++)if(q->boards[i][0x314] && ((uint16_t)t64v_read_be16(q->boards[i]+0x322)&0x1000U))break;
        if(i<4){
            r.active_index=i;s.scene[0x149]=0;t64v_write_be16(s.scene+70,(int16_t)(i+1));
            r.stop_pc=0x800257D0U;r.sp=sp-24U;r.ra=0x80013DECU;r.a0=0x800DEB98U;
            /* F12 is zero for original pause gain request. */
        }else{r.stop_pc=0x800151E8U;r.ra=r.stop_pc;r.a0=0x800DEB98U;}
    }else{
        r.branch=3;r.active_index=first;r.sp=sp-88U;r.ra=0x80013C04U;
        r.a0=r.s0=entry->parent.source_player_addresses[first];r.s1=0x800DEB98U;
        rc=t64v_rom_board_pre_dispatch(rom,q->boards[first],t64v_read_be16(s.scene+4),&s.event,&r.stop_pc);
        if(rc){free(q);return rc;}
        r.v0=(uint32_t)(int32_t)t64v_read_be16(q->boards[first]+0x318);
    }
    *setup=s;*slot=*q;free(q);
    memcpy(entry->parent.source_scene_be64,s.scene,64);
    /* Controller view follows the actual updated board words. */
    for(i=0;i<4;i++)memcpy(entry->parent.controller.player_words_be4[i],slot->boards[i]+0x320,4);
    entry->source_stop_pc=r.stop_pc;*out=r;return 0;
}

int t64v_rom_board_selector3_m492(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardNextWorkerM485 *worker,T64VBoardSelector3M492 *out)
{
    return begin(rom,setup,entry,slot,worker,out,0);
}
int t64v_rom_board_result_begin_m507(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardNextWorkerM485 *worker,T64VBoardSelector3M492 *out)
{
    return begin(rom,setup,entry,slot,worker,out,1);
}
