#include "t64v_board_active_normal_internal.h"
#include "t64v_state0_finish_m495.h"
#include "t64v_board_complete_internal.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_shape5_rom.h"
#include "../src/recovered/collision5.h"
#include "../src/recovered/drop_timing.h"
#include <stdlib.h>
#include <string.h>
#define H(o) t64v_read_be16(b+(o))
#define W(o,v) t64v_write_be16(b+(o),(v))
static int collision(T64VRom *rom,const uint8_t *b,uint32_t *event)
{
    uint8_t shape[25];T64VCollisionBoard c;
    int rc=t64v_rom_shape5_load(rom,H(0x348),H(0x34c),H(0x350),b[0x2c4],shape);
    if(rc)return rc;
    c=(T64VCollisionBoard){H(0x34a),H(0x374),H(0x376),H(0x358),H(0x35a),b+0x378};
    if(!t64v_can_place_shape5(&c,shape,0,1))*event|=4U;
    return 0;
}
int t64v_rom_state0_finish_m495(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardStateM493 *prefix,const T64VPieceStepM494 *piece,
    T64VBoardStateM493 *out)
{
    T64VBoardStateM493 r={0};T64VBoardCreateSlotM472 *q;
    uint32_t event;unsigned i,j,count=0;uint8_t *b;int rc=0;
    if(!rom || !setup || !entry || !slot || !layout || !prefix || !piece || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{setup,sizeof(*setup)},
       {entry,sizeof(*entry)},{slot,sizeof(*slot)},{layout,sizeof(*layout)},{prefix,sizeof(*prefix)},
       {piece,sizeof(*piece)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    i=prefix->next.active_index;
    if(i>=4 || prefix->completed || prefix->next.branch!=3 || prefix->next.stop_pc!=0x8001330CU ||
       prefix->step_a1!=1 || prefix->step_ra!=0x800134D8U || piece->stop_pc!=prefix->step_ra ||
       piece->return_ra!=prefix->step_ra || piece->helper_calls!=4 || piece->return_sp!=prefix->next.sp ||
       entry->source_stop_pc!=piece->stop_pc || !t64v_board_sweep_scene(setup->scene,entry->parent.source_selected_pc,entry->parent.source_after_jal_register_a0) ||
       prefix->next.saved_flags!=entry->parent.source_after_jal_register_a0 ||
       prefix->next.v0 ||
       prefix->next.s0!=entry->parent.source_player_addresses[i] || prefix->next.a0!=prefix->next.s0 ||
       prefix->next.s1!=0x800DEB98U || prefix->next.ra!=0x80013C04U ||
       entry->source_parent_sp_after_alloc<88U || prefix->next.sp!=entry->source_parent_sp_after_alloc-88U ||
        slot->index!=4 || slot->stop_pc!=0x80012DB4U ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    for(j=0;j<4;j++){
        uint32_t a=entry->parent.source_player_addresses[j];
        if(a<0x80000000U || a>0x80800000U-2304U || (a&3U) ||
           t64v_read_be16(slot->boards[j]+0x312)!=(int16_t)j ||
           slot->boards[j][0x314]!=entry->parent.controller.player_status4[j] ||
           memcmp(slot->boards[j]+0x320,entry->parent.controller.player_words_be4[j],4))return -1;
        for(unsigned k=0;k<j;k++){uint32_t v=entry->parent.source_player_addresses[k];if(a<v+2304U && v<a+2304U)return -1;}
        count+=!!slot->boards[j][0x314];
    }
    if(count!=slot->active_ordinal || (int)count!=t64v_read_be16(setup->scene+4))return -1;
    b=slot->boards[i];
    if(!b[0x314] || H(0x318)!=0 || (H(0x31a)!=0 && H(0x31a)!=1) ||
       prefix->phase_valid!=(uint32_t)!b[0x2c5] ||
       prefix->saved_y!=(uint32_t)(int32_t)(int16_t)prefix->saved_y ||
       H(0x374)<1 || H(0x374)>20 || H(0x376)<1 || H(0x376)>32 ||
       H(0x358)<-10 || H(0x358)>20 || H(0x35a)<-64 || H(0x35a)>32)return -1;
    q=malloc(sizeof(*q));if(!q)return -1;*q=*slot;b=q->boards[i];event=setup->event;
    if(!H(0x31a)){
        if((uint32_t)(int32_t)H(0x35a)!=prefix->saved_y){
            if(b[0x2c5])rc=collision(rom,b,&event);
            W(0x360,27);W(0x362,0);W(0x364,0);
        }else if(!b[0x2c5] && prefix->phase_value){
            if(H(0x35e)>0 && !H(0x326)){free(q);return -1;}
            if(!t64v_drop_phase_eighths(H(0x35e),H(0x326)))rc=collision(rom,b,&event);
        }
    }
    if(rc){free(q);return rc;}
    r.next=prefix->next;
    rc=t64v_rom_board_complete_internal(rom,setup,entry,q,layout,i,&event,&r);
    if(rc){free(q);return rc;}
    *slot=*q;free(q);setup->event=event;
    for(j=0;j<4;j++)memcpy(entry->parent.controller.player_words_be4[j],slot->boards[j]+0x320,4);
    entry->source_stop_pc=r.next.stop_pc;*out=r;return 0;
}
#undef H
#undef W
