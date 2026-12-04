#include "t64v_active_sweep_m496.h"
#include "t64v_result_countdown_m507.h"
#include "t64v_board_active_normal_internal.h"
#include "../src/recovered/scene_input_clear.h"
#include "t64v_score_sweep_m502.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene_update_player_selector.h"
#include "../src/recovered/board_create_progress_m473.h"
#include "../src/recovered/scene_data_word_encode.h"
#include "../src/recovered/scene_data_word_transform.h"
#include <stdlib.h>
#include <string.h>
static int sweep_common(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out,int result,T64VHighscoreSaveM524 *save)
{
    T64VBoardStartAudioM481 staged_audio;T64VHighscoreSaveM524 staged_save;
    T64VOriginalSetupStateM468 s;T64VOriginalUpdateHandlerEntry e;
    T64VBoardCreateSlotM472 *q;T64VActiveSweepM496 r={0};
    T64VBoardSelector3M492 a;T64VBoardStateM493 st,done;T64VPieceStepM494 piece;
    unsigned i,j,expected=0;int rc=-1;int16_t count;
    if(!rom || !setup || !entry || !slot || !layout || !worker || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{entry,sizeof(*entry)},{slot,sizeof(*slot)},
        {layout,sizeof(*layout)},{worker,sizeof(*worker)},{out,sizeof(*out)},{audio,audio?sizeof(*audio):0},{save,save?sizeof(*save):0}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    if(!t64v_board_sweep_scene(setup->scene,entry->parent.source_selected_pc,entry->parent.source_after_jal_register_a0) ||
       (result!=(entry->parent.source_selected_pc!=0x800151B0U)))return -1;
    q=malloc(sizeof(*q));if(!q)return -1;*q=*slot;s=*setup;e=*entry;
    if(audio)staged_audio=*audio;
    if(save)staged_save=*save;
    for(i=0;i<4;i++)if(q->boards[i][0x314])expected|=1U<<i;
    if((result?t64v_rom_board_result_begin_m507(rom,&s,&e,q,worker,&a):
        t64v_rom_board_selector3_m492(rom,&s,&e,q,worker,&a)) || a.branch!=3)goto done;
    r.saved_flags=a.saved_flags;
    while(a.active_index<4){
        i=a.active_index;
        if(r.completed_mask&(1U<<i))goto done;
        if(t64v_rom_board_state_with_status_m502(rom,&s,&e,q,layout,&a,audio?&staged_audio:NULL,&st))goto done;
        if(!st.completed){
            if(t64v_rom_piece_step_m494(rom,&s,&e,q,&st,&piece) ||
               t64v_rom_state0_finish_m495(rom,&s,&e,q,layout,&st,&piece,&done))goto done;
        }else done=st;
        r.completed_mask|=1U<<i;r.completed_count++;
        a=done.next;
        if(a.active_index<4 && a.active_index<=i)goto done;
    }
    if(r.completed_mask!=expected || a.stop_pc!=t64v_board_sweep_return(e.parent.source_selected_pc) || e.source_stop_pc!=a.stop_pc)goto done;
    count=t64v_read_be16(s.scene+4);r.call_sp=e.source_parent_sp_after_alloc;
    if(result && e.parent.source_selected_pc==0x800154ECU){
        if(r.completed_count!=1 || r.completed_mask!=(uint16_t)t64v_read_be16(s.scene+64))goto done;
        if(t64v_read_be16(q->boards[i]+0x8ec)>=3){
            if(!save || t64v_rom_highscore_commit_m524(rom,s.scene,q->boards[i],&staged_save))goto done;
        }else if(t64v_rom_highscore_name_m523(rom,s.scene,q->boards[i],s.input,&s.event))goto done;
        r.branch=10;r.stop_pc=0x80015580U;
    }else if(result && e.parent.source_selected_pc==0x80015510U){
        r.branch=8;r.stop_pc=0x80013F44U;r.call_a0=r.saved_flags;r.call_ra=0x80015520U;
    }else if(result && e.parent.source_selected_pc==0x80015428U){
        /* The completed sweep has already verified each board's physical
         * index. Its one active board must be the one returned by 1445C. */
        unsigned mask = (uint16_t)t64v_read_be16(s.scene + 64);
        if (r.completed_mask != mask || r.completed_count != 1U) goto done;
        const uint8_t *board = q->boards[i];
        if (t64v_read_be16(board + 0x2e6) != 0 || t64v_read_be16(board + 0x2e8) != 2)
            goto done;
        if (t64v_read_be16(s.scene + 8) == 0) {
            if (t64v_original_objective_progress_m522(s.scene, sizeof(s.scene),
                    board, sizeof(q->boards[i]))) goto done;
            t64v_write_be16(s.scene + 30, 1);
        }
        r.branch = 9;
        r.stop_pc = 0x80015580U;
    }else if(result && e.parent.source_selected_pc==0x800154A4U){
        int max=0;
        for(i=0;i<4;i++)if(q->boards[i][0x314]){
            int wins=t64v_read_be16(q->boards[i]+0x2fe);
            if(wins>max)max=wins;
        }
        t64v_write_be16(s.scene+30,max>=3?8:1);
        r.branch=6;r.stop_pc=0x80015580U;
    }else if(result && e.parent.source_selected_pc==0x800154D4U){
        s.scene[0x149]=0;t64v_write_be16(s.scene+30,10);
        r.branch=7;r.stop_pc=0x80015580U;
    }else if(result){
        /* Actual selector4: clear all input slots, then timer branch. */
        if(t64v_original_four_slot_input_clear(s.input,15U))goto done;
        if(t64v_read_be16(s.scene+8)<=0){
            s.scene[0x149]=0;t64v_write_be16(s.scene+8,240);
            t64v_write_be16(s.scene+30,t64v_read_be16(s.scene+32));
        }
        r.branch=5;r.stop_pc=0x80015580U;
        memcpy(e.parent.controller.controller_input64,s.input,64);
    }else if(count>=2){
        /* Actual 80014098(a0=0): count surviving players, then
         * assign rank to newly eliminated boards. */
        int rank=count+1;
        for(j=0;j<4;j++)if(q->boards[j][0x314] && q->boards[j][0x32a])rank--;
        for(j=0;j<4;j++){
            uint8_t *b=q->boards[j];
            if(b[0x314] && b[0x32a] && b[0x32a]!=b[0x32b])t64v_write_be16(b+0x308,(int16_t)rank);
        }
        r.branch=1;r.stop_pc=0x80014CC0U;r.call_ra=0x80015220U;
        r.call_a0=(uint32_t)((int32_t)t64v_read_be16(s.scene+64)^(int32_t)t64v_read_be16(s.scene+66));
    }else{
        if(t64v_read_be16(s.scene+66)){
            r.branch=2;r.stop_pc=0x8001434CU;r.call_ra=0x80015244U;
        }else{
            T64VOriginalUpdatePlayerSelector selected={0};
            memcpy(selected.source_selector_be2,s.scene+64,2);
            memcpy(selected.source_player_pointer_words4,e.parent.source_player_addresses,sizeof(selected.source_player_pointer_words4));
            if(t64v_original_update_player_selector(&selected))goto done;
            for(j=0;j<4;j++)if(selected.source_return_v0==e.parent.source_player_addresses[j])break;
            if(j<4 && t64v_read_be16(q->boards[j]+0x2e8)==2 &&
               t64v_read_be16(q->boards[j]+0x338)>=25 && t64v_read_be16(q->boards[j]+0x318)==4){
                r.branch=3;r.stop_pc=0x8001434CU;r.call_ra=0x800152D4U;
            }else{
                r.branch=4;r.stop_pc=0x80015580U;
                /* common scene-change clear only applies to count>=2. */
            }
        }
    }
    /* a0 is not a live argument at no-argument helpers or common tail. */
    memcpy(e.parent.source_scene_be64,s.scene,64);
    e.source_stop_pc=r.stop_pc;*setup=s;*entry=e;*slot=*q;*out=r;if(audio)*audio=staged_audio;if(save)*save=staged_save;rc=0;
done:
    free(q);return rc;
}

int t64v_rom_active_sweep_m496(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VActiveSweepM496 *out)
{
    return sweep_common(rom,setup,entry,slot,layout,worker,NULL,out,0,NULL);
}
int t64v_rom_score_sweep_m502(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if(!audio)return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,0,NULL);
}

int t64v_rom_result_sweep_m507(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if(!audio || !entry || !setup || entry->parent.source_selected_pc!=0x800153F4U ||
       !t64v_board_result_sweep_scene(setup->scene))return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,NULL);
}

int t64v_rom_round_sweep_m508(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if(!audio || !entry || (entry->parent.source_selected_pc!=0x800154A4U &&
       entry->parent.source_selected_pc!=0x800154D4U))return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,NULL);
}

int t64v_rom_final_menu_sweep_m511(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if(!audio || !entry || !setup || entry->parent.source_selected_pc!=0x80015510U ||
       !t64v_board_final_menu_scene(setup->scene))return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,NULL);
}

int t64v_rom_objective_sweep_m522(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if (!audio || !entry || entry->parent.source_selected_pc != 0x80015428U) return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,NULL);
}

int t64v_rom_single_countdown_sweep_m521(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if(!audio || !entry || !setup || entry->parent.source_selected_pc!=0x800153F4U ||
       !t64v_board_single_countdown_scene(setup->scene))return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,NULL);
}

int t64v_rom_highscore_sweep_m523(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if(!audio || !entry || !setup || entry->parent.source_selected_pc!=0x800154ECU ||
       !t64v_board_highscore_scene(setup->scene))return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,NULL);
}

/* Original 1489C active-name path. The original persistent record
 * transaction starts on the following update, not the third A edge. */
int t64v_rom_highscore_name_m523(T64VRom *rom,uint8_t s[360],uint8_t b[2304],
    const uint8_t pads[64],uint32_t *event)
{
    if(!rom || !s || !b || !pads || !event || !rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {s,360},{b,2304},{pads,64},{event,sizeof(*event)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) ||
       !t64v_board_highscore_scene(s))return -1;
    int port=t64v_read_be16(b+0x312),index=t64v_read_be16(b+0x8ec);
    if(port<0 || port>3 || t64v_read_be16(s+64)!=(1<<port) ||
       !b[0x314] || index<0 || index>=3 || t64v_read_be16(b+0x324))return -1;
    for(unsigned i=0;i<3;i++)if(b[0x8eeU + i]>=38)return -1;
    uint8_t alphabet[38];
    int rc=t64v_rom_read(rom,0x464E8U,alphabet,sizeof(alphabet));if(rc)return rc;
    uint32_t flags=(uint16_t)t64v_read_be16(b+0x322)|(uint16_t)t64v_read_be16(pads+16*port+6);
    uint8_t *g=s+72+64*port;
    g[23]=(uint8_t)port;
    if(flags&0x9000U){
        ++index;t64v_write_be16(b+0x8ec,index);
        if(index>=3 && !memcmp(b+0x8f1,"SEX",3))memset(b+0x8ee,37,3);
        *event|=0x800U;
    }else if(flags&0x4000U){
        if(index){--index;t64v_write_be16(b+0x8ec,index);*event|=0x40U;}
    }else{
        int old=b[0x8eeU + index],v=old;
        if(flags&0x500U)++v;
        if(v>=38)v=0;
        if(flags&0xa00U)--v;
        if(v<0)v=37;
        b[0x8eeU + index]=(uint8_t)v;
        if(v!=old)*event|=0x400U;
    }
    t64v_write_be16(s+8,30);s[0x149]=1;
    for(unsigned i=0;i<3;i++)b[0x8f1+i]=alphabet[b[0x8eeU + i]];
    t64v_write_be16(g+4,112);t64v_write_be16(g+6,16);t64v_write_be16(g+8,21);
    if(index<3){t64v_write_be16(g+2,134+18*index);g[22]=1;}
    return 0;
}

int t64v_rom_highscore_commit_m524(T64VRom *rom,uint8_t s[360],uint8_t b[2304],
    T64VHighscoreSaveM524 *save)
{
    if(!rom || !s || !b || !save || !rom->file || !rom->fully_verified)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {s,360},{b,2304},{save,sizeof(*save)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       !t64v_board_highscore_scene(s))return -1;
    int port=t64v_read_be16(b+0x312),mode=t64v_read_be16(b+0x2e8),
        category=t64v_read_be16(b+0x2e6),index=t64v_read_be16(b+0x8ec);
    if(port<0 || port>3 || t64v_read_be16(s+64)!=(1<<port) ||
       !b[0x314] || index!=3 || t64v_read_be16(b+0x324) ||
       mode<1 || mode>3 || category<0 || category>2)return -1;
    for(unsigned i=0;i<3;i++)if(b[0x8eeU+i]>=38)return -1;
    uint8_t alphabet[38];
    int rc=t64v_rom_read(rom,0x464E8U,alphabet,sizeof(alphabet));if(rc)return rc;
    T64VHighscoreSaveM524 staged=*save;
    int rank=t64v_read_be16(b+0x8ea);
    if(s[0x149]){
        uint32_t coded[97],plain[97];
        for(unsigned i=0;i<97;i++)coded[i]=t64v_read_be32(staged.encoded+4*i);
        if(t64v_original_scene_data_word_transform(plain,coded,388,97))return -1;
        for(unsigned i=0;i<97;i++)t64v_write_be32(staged.working+4*i,plain[i]);
        uint8_t *records=staged.working+120*category+40*mode-12;
        int32_t score=(int32_t)t64v_read_be32(b+0x2d4);
        rank=5;
        if((int32_t)t64v_read_be32(records+32)<score){
            rank=4;
            while(rank>0 && (int32_t)t64v_read_be32(records+8*(rank-1))<score){
                memcpy(records+8*rank,records+8*(rank-1),8);--rank;
            }
            t64v_write_be32(records+8*rank,(uint32_t)score);
            memcpy(records+8*rank+4,b+0x8f1,3);
            int level=t64v_read_be16(b+0x32e);
            records[8*rank+7]=(uint8_t)(level>=100?99:level);
            for(unsigned i=0;i<97;i++)plain[i]=t64v_read_be32(staged.working+4*i);
            if(t64v_scene_data_word_encode(coded,plain,388,97))return -1;
            for(unsigned i=0;i<97;i++)t64v_write_be32(staged.encoded+4*i,coded[i]);
            t64v_write_be32(staged.encoded+388,coded[96]);
            staged.next_block=0;staged.operation_flag=2;
        }
    }
    uint8_t *g=s+72+64*port;g[23]=(uint8_t)port;
    t64v_write_be16(b+0x8ea,rank);
    s[0x149]=0;
    for(unsigned i=0;i<3;i++)b[0x8f1+i]=alphabet[b[0x8eeU+i]];
    t64v_write_be16(g+4,112);t64v_write_be16(g+6,16);t64v_write_be16(g+8,21);
    if(t64v_read_be16(s+8)<=0)t64v_write_be16(s+30,10);
    *save=staged;return 0;
}
int t64v_rom_highscore_sweep_m524(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out,T64VHighscoreSaveM524 *save)
{
    if(!audio || !entry || !setup || !save || entry->parent.source_selected_pc!=0x800154ECU ||
       !t64v_board_highscore_scene(setup->scene))return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,save);
}

int t64v_rom_single_retry_sweep_m525(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out)
{
    if(!audio || !entry || !setup || entry->parent.source_selected_pc!=0x80015510U ||
       !t64v_board_single_retry_scene(setup->scene))return -1;
    return sweep_common(rom,setup,entry,slot,layout,worker,audio,out,1,NULL);
}
