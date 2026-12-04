#include "t64v_board_active_normal_internal.h"
#include "t64v_board_state_m493.h"
#include "t64v_score_sweep_m502.h"
#include "t64v_board_complete_internal.h"
#include "t64v_state1_lock_m498.h"
#include "t64v_entry_delay_m499.h"
#include "t64v_line_clear_m500.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_board_prelude_rom.h"
#include "t64v_board_dispatch_rom.h"
#include "t64v_board_epilogue_rom.h"
#include "../src/recovered/drop_timing.h"
#include "../src/recovered/offset_smoothing.h"
#include "../src/recovered/board_state8_grid_advance.h"
#include <stdlib.h>
#include <string.h>
int t64v_rom_board_complete_internal(T64VRom *rom,
    const T64VOriginalSetupStateM468 *setup,const T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *q,const T64VBoardCreateLayoutM474 *layout,
    unsigned i,uint32_t *event_word,T64VBoardStateM493 *r)
{
    uint8_t *b=q->boards[i];uint32_t event=*event_word,sp=entry->source_parent_sp_after_alloc;
    unsigned j;int rc;
    rc=t64v_rom_board_worker_epilogue(rom,b,&event,layout->descriptors[i][0x27],t64v_read_be16(layout->descriptors[i]+0x24));
    if(rc)return rc;
    r->completed=1;
    for(j=i+1;j<4;j++)if(q->boards[j][0x314])break;
    if(j<4){
        r->next.active_index=j;r->next.a0=r->next.s0=entry->parent.source_player_addresses[j];
        rc=t64v_rom_board_pre_dispatch(rom,q->boards[j],t64v_read_be16(setup->scene+4),&event,&r->next.stop_pc);
        if(rc)return rc;
        r->next.v0=(uint32_t)(int32_t)t64v_read_be16(q->boards[j]+0x318);
    }else{
        r->next.active_index=UINT32_MAX;r->next.stop_pc=t64v_board_sweep_return(entry->parent.source_selected_pc);r->next.sp=sp;
        r->next.ra=r->next.stop_pc;r->next.s0=0x800DEA20U;r->next.a0=entry->parent.source_player_addresses[3];
        /* Caller S1 and volatile V0 are outside this report's live contract. */
        r->next.s1=0;r->next.v0=0;
    }
    *event_word=event;return 0;
}

int t64v_rom_board_state_with_status_m502(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardSelector3M492 *current,T64VBoardStartAudioM481 *audio,T64VBoardStateM493 *out)
{
    T64VBoardStateM493 r={0};T64VBoardStartAudioM481 staged_audio;
    T64VBoardCreateSlotM472 *q;
    uint8_t *b,scene[360];uint32_t event,target,sp;unsigned i,j,count=0;
    int16_t state,delta,pos;uint16_t mask;int rc;
    if(!rom || !setup || !entry || !slot || !layout || !current || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {layout,sizeof(*layout)},{current,sizeof(*current)},{out,sizeof(*out)},{audio,audio?sizeof(*audio):0}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    i=current->active_index;sp=entry->source_parent_sp_after_alloc;
    if(i>=4 || current->branch!=3 || entry->source_stop_pc!=current->stop_pc ||
       !t64v_board_sweep_scene(setup->scene,entry->parent.source_selected_pc,entry->parent.source_after_jal_register_a0) ||
       current->saved_flags!=entry->parent.source_after_jal_register_a0 ||

       sp<88U || current->sp!=sp-88U || current->ra!=0x80013C04U ||
       current->s0!=entry->parent.source_player_addresses[i] ||
       current->s1!=0x800DEB98U || current->a0!=current->s0 ||
       slot->index!=4 || slot->stop_pc!=0x80012DB4U ||
       !slot->boards[i][0x314] || memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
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
    state=t64v_read_be16(slot->boards[i]+0x318);
    if(current->v0!=(uint32_t)(int32_t)state || t64v_read_be16(slot->boards[i]+0x31a)!=state)return -1;
    rc=t64v_rom_board_state_target(rom,state,&target);
    if(rc==T64V_ROM_ERR_BOUND)target=0x80013A18U;else if(rc)return rc;
    if(target!=current->stop_pc)return -1;
    r.next=*current;
    if(target==0x800134ACU){
        const uint8_t *v=slot->boards[i];
        r.saved_y=(uint32_t)(int32_t)t64v_read_be16(v+0x35a);
        if(!v[0x2c5]){
            if(t64v_read_be16(v+0x35e)>0 && !t64v_read_be16(v+0x326))return -1;
            r.phase_valid=1;r.phase_value=(uint32_t)t64v_drop_phase_eighths(t64v_read_be16(v+0x35e),t64v_read_be16(v+0x326));
        }
        r.next.stop_pc=0x8001330CU;r.step_a1=1;r.step_ra=0x800134D8U;
        entry->source_stop_pc=r.next.stop_pc;*out=r;return 0;
    }
    if(target!=0x80013A10U && target!=0x80013A18U &&
       target!=0x80013590U && target!=0x8001378CU && target!=0x800138DCU && target!=0x80013924U && target!=0x800139C0U && target!=0x80013600U && target!=0x80013640U)return -1;
    q=malloc(sizeof(*q));if(!q)return -1;*q=*slot;b=q->boards[i];event=setup->event;
    if(audio)staged_audio=*audio;
    memcpy(scene,setup->scene,sizeof(scene));
    mask=(uint16_t)t64v_read_be16(setup->scene+66);
    if(state==2 || state==3){rc=t64v_rom_line_clear_m500(rom,b,scene,&event,audio?&staged_audio:NULL);if(rc){free(q);return rc;}}
    if(state==4 || state==5 || state==6 || state==7){
        rc=t64v_rom_entry_delay_m499(rom,b,t64v_read_be16(setup->scene+4),t64v_read_be16(setup->scene+28),&mask,&event);
        if(rc){free(q);return rc;}
    }
    if(target==0x80013A10U && t64v_original_state8_grid_advance(b)){free(q);return -1;}
    if(target==0x80013590U){
        delta=t64v_read_be16(b+0x354);pos=t64v_read_be16(b+0x352);
        if(delta){t64v_offset_smooth(&delta,&pos);t64v_write_be16(b+0x354,delta);t64v_write_be16(b+0x352,pos);}
        else {rc=t64v_rom_state1_lock_m498(rom,b,layout->descriptors[i],setup->scene[0x14c],&event);if(rc){free(q);return rc;}}
    }
    rc=t64v_rom_board_complete_internal(rom,setup,entry,q,layout,i,&event,&r);
    if(rc){free(q);return rc;}
    *slot=*q;free(q);setup->event=event;memcpy(setup->scene,scene,sizeof(scene));t64v_write_be16(setup->scene+66,(int16_t)mask);
    for(j=0;j<4;j++)memcpy(entry->parent.controller.player_words_be4[j],slot->boards[j]+0x320,4);
    entry->source_stop_pc=r.next.stop_pc;*out=r;if(audio)*audio=staged_audio;return 0;
}

int t64v_rom_board_state_m493(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardSelector3M492 *current,T64VBoardStateM493 *out)
{
    return t64v_rom_board_state_with_status_m502(rom,setup,entry,slot,layout,current,NULL,out);
}
