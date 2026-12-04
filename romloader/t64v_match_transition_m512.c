#include "t64v_match_transition_m512.h"
#include "t64v_session_feed_m551_internal.h"
#include "t64v_active_return_m497.h"
#include "t64v_old_resource_internal.h"
#include "t64v_menu_geometry_internal.h"
#include "../src/recovered/scene4_original_mode_code.h"
#include "../src/recovered/score_award_commit_m408.h"
#include "../src/recovered/score_global_status_notify_m409.h"
#include "t64v_board_active_normal_internal.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/board_create_return_m478.h"
#include <stdlib.h>
#include <string.h>
static int finish(T64VRom *rom,T64VMultiFrameM505 *n,const uint8_t pads[64],
    T64VMatchTransitionM512 *r,uint32_t target,T64VBoardStartResourceM483 *resource,T64VPadFeedM551 *feed)
{
    T64VBoardStartTailM480 tail={.event_filter=n->worker.event_history};
    T64VBoardStartEventsM481 events;T64VBoardStartProducerM482 producer;
    int rc=t64v_original_board_start_tail_m480(&n->setup,&n->entry,&n->finish,&tail);if(rc)return rc;
    r->filtered_event=tail.event_after;
    rc=t64v_rom_board_start_events_m481(rom,&n->setup,&n->entry,&tail,&n->audio,&events);if(rc)return rc;
    if(resource){
        T64VBoardStartResourceReportM483 old;
        rc=t64v_original_board_start_resource_m483(&n->setup,&n->entry,&events,resource,&old);if(rc)return rc;
    }
    rc=t64v_original_board_start_producer_m482(&n->setup,&n->entry,&n->slot,&events,&n->graph,&producer);if(rc)return rc;
    rc=t64v_pad_suffix_m611(feed,n->setup.scene,&n->finish.global_seed,&n->finish.global_800dd554);if(rc)return rc;
    rc=t64v_pad_feed_m551(n->setup.input,pads,feed);if(rc)return rc;
    rc=t64v_rom_board_next_worker_m485(rom,&n->setup,&n->entry,&n->slot,&producer,&n->graph,&n->worker);if(rc)return rc;
    r->next_pc=n->worker.stop_pc;return r->next_pc==target?0:-1;
}
static int match_transition_feed(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VFinalMenuM511 *menu,T64VMatchTransitionM512 *out,T64VPadFeedM551 *feed)
{
    if(!rom || !pads || !frame || !menu || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{frame,sizeof(*frame)},{menu,sizeof(*menu)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       frame->worker.stop_pc!=0x80015510U || frame->entry.source_stop_pc!=0x80015580U ||
       menu->stop_pc!=0x80015580U || menu->next_pc || menu->sweep.branch!=8 ||
       menu->sweep.stop_pc!=0x80013F44U || menu->sweep.call_ra!=0x80015520U ||
       menu->sweep.call_sp!=frame->entry.source_parent_sp_after_alloc ||
       menu->sweep.saved_flags!=frame->entry.parent.source_after_jal_register_a0 ||
       !(menu->sweep.saved_flags&0x9000U) || menu->sweep.call_a0!=menu->sweep.saved_flags ||
       !t64v_board_final_confirm_scene(frame->setup.scene,0) ||
       menu->branch!=(frame->setup.scene[0x149]?3U:2U))return -1;
    unsigned mask=0,count=0;
    for(unsigned i=0;i<4;i++){
        if(t64v_read_be16(frame->slot.boards[i]+0x324))return -1;
        if(frame->slot.boards[i][0x314]){mask|=1U<<i;count++;}
    }
    if(menu->sweep.completed_mask!=mask || menu->sweep.completed_count!=count ||
       count!=(unsigned)t64v_read_be16(frame->setup.scene+4))return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return -1;*n=*frame;
    T64VMatchTransitionM512 r={.branch=menu->branch};
    int rc=t64v_rom_final_menu_return_m511(rom,&n->setup,&n->entry,&n->slot,&n->finish);
    if(!rc)rc=finish(rom,n,pads,&r,menu->branch==2?0x80015104U:0x8001FD18U,NULL,feed);
    if(!rc){*frame=*n;*out=r;}
    free(n);return rc;
}
int t64v_rom_match_transition_m512(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VFinalMenuM511 *menu,T64VMatchTransitionM512 *out)
{
    return match_transition_feed(rom,pads,frame,menu,out,NULL);
}
static int create(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out,T64VBoardStartResourceM483 *resource,int single,T64VPadFeedM551 *feed)
{
    if(!rom || !layout || !arena || !arena->bytes || !pads || !frame || !out ||
       arena->capacity<8 || arena->capacity>0x700U || (!saved && saved_bytes))return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {layout,sizeof(*layout)},{arena,sizeof(*arena)},{arena->bytes,arena->capacity},
        {saved,saved_bytes},{pads,64},{frame,sizeof(*frame)},{out,sizeof(*out)},
        {resource,resource?sizeof(*resource):0}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       frame->worker.stop_pc!=0x80015104U || frame->entry.source_stop_pc!=0x80015104U ||
       frame->entry.parent.source_selected_pc!=0x80015104U ||
       t64v_read_be16(frame->setup.scene+28)!=0 || t64v_read_be16(frame->setup.scene+30)!=0 ||
       (resource?(single?!t64v_board_single_start_scene(frame->setup.scene,1):
        !t64v_board_join_start_scene(frame->setup.scene,1)):
        (single==2?!t64v_board_single_replay_scene(frame->setup.scene):
        !t64v_board_result_shape(frame->setup.scene))))return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));
    T64VBoardCreateLoopM477 *loop=malloc(sizeof(*loop));
    uint8_t *storage=malloc(arena->capacity);
    if(!n || !loop || !storage){free(n);free(loop);free(storage);return -1;}
    *n=*frame;loop->slot=n->slot;loop->layout=*layout;loop->arena=*arena;
    memcpy(storage,arena->bytes,arena->capacity);loop->arena.bytes=storage;
    T64VBoardCreatePrefixM471 prefix={.global_seed=n->finish.global_seed};
    T64VBoardStartResourceM483 a; if(resource)a=*resource;
    T64VMatchTransitionM512 r={.branch=single==2?10U:single?8U:resource?6U:4U};uint8_t table[16];
    int rc=t64v_rom_read(rom,0x464D8U,table,sizeof(table));if(rc)goto done;
    for(unsigned i=0;i<4;i++)prefix.layout_table[i]=t64v_read_be32(table+4*i);
    rc=t64v_original_board_create_prefix_m471(&n->setup,&n->entry,&prefix);if(rc)goto done;
    loop->slot.index=loop->slot.active_ordinal=0;loop->slot.stop_pc=prefix.stop_pc;
    rc=t64v_rom_board_create_loop_m477(rom,&n->setup,&n->entry,&prefix,loop,saved,saved_bytes);if(rc)goto done;
    n->slot=loop->slot;
    rc=t64v_original_board_create_return_m478(&n->setup,&n->entry,&prefix,&n->slot);if(rc)goto done;
    rc=t64v_rom_board_create_finish_m479(rom,&n->setup,&n->entry,&prefix,&n->slot,&n->finish);if(rc)goto done;
    rc=finish(rom,n,pads,&r,0x80015150U,resource?&a:NULL,feed);if(rc)goto done;
    if(resource)*resource=a;
    *frame=*n;*layout=loop->layout;memcpy(arena->bytes,storage,arena->capacity);
    arena->cursor=loop->arena.cursor;*out=r;
done:
    free(n);free(loop);free(storage);return rc;
}

int t64v_rom_rematch_create_m512(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out)
{
    return create(rom,layout,arena,saved,saved_bytes,pads,frame,out,NULL,0,NULL);
}
int t64v_rom_join_create_m516(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out,
    T64VBoardStartResourceM483 *resource)
{
    if(!resource)return -1;
    return create(rom,layout,arena,saved,saved_bytes,pads,frame,out,resource,0,NULL);
}
static int start_transition(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VOuterSetupM513 *join,T64VMatchTransitionM512 *out,int single,T64VPadFeedM551 *feed)
{
    if(!rom || !pads || !frame || !join || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{frame,sizeof(*frame)},{join,sizeof(*join)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       !t64v_board_outer_history(frame->setup.scene,frame->entry.parent.source_selected_pc) ||
       frame->worker.stop_pc!=0x8001FD18U || frame->entry.source_stop_pc!=0x800202D8U ||
       join->action!=(single?T64V_OUTER_SETUP_SINGLE_START:T64V_OUTER_SETUP_JOIN_START) || join->next_pc!=0x800202D8U ||
       (single?!t64v_board_single_start_scene(frame->setup.scene,0):!t64v_board_join_start_scene(frame->setup.scene,0)) ||
       memcmp(frame->setup.scene,frame->entry.parent.source_scene_be64,64))return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return -1;*n=*frame;
    T64VMatchTransitionM512 r={.branch=single?7U:5U};
    T64VBoardStartTailM480 tail={.event_filter=n->worker.event_history};
    T64VBoardStartEventsM481 events;T64VBoardStartProducerM482 producer;
    t64v_original_dispatch_event_gate(&n->setup,&tail);
    r.filtered_event=tail.event_after;n->entry.source_stop_pc=tail.stop_pc;
    memcpy(n->entry.parent.source_scene_be64,n->setup.scene,64);
    int rc=t64v_rom_board_start_events_m481(rom,&n->setup,&n->entry,&tail,&n->audio,&events);
    if(rc)goto done;
    rc=t64v_original_board_start_producer_m482(&n->setup,&n->entry,&n->slot,&events,&n->graph,&producer);
    if(rc)goto done;
    rc=t64v_pad_suffix_m611(feed,n->setup.scene,&n->finish.global_seed,&n->finish.global_800dd554);if(rc)goto done;
    rc=t64v_pad_feed_m551(n->setup.input,pads,feed);if(rc)goto done;
    rc=t64v_rom_board_next_worker_m485(rom,&n->setup,&n->entry,&n->slot,&producer,&n->graph,&n->worker);
    if(rc)goto done;
    r.next_pc=n->worker.stop_pc;
    if(r.next_pc!=0x80015104U){rc=-1;goto done;}
    *frame=*n;*out=r;
done:
    free(n);return rc;
}

int t64v_rom_join_transition_m516(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VOuterSetupM513 *join,T64VMatchTransitionM512 *out)
{
    return start_transition(rom,pads,frame,join,out,0,NULL);
}
int t64v_rom_single_transition_m519(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VOuterSetupM513 *ready,T64VMatchTransitionM512 *out)
{
    return start_transition(rom,pads,frame,ready,out,1,NULL);
}
int t64v_rom_single_create_m519(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out,
    T64VBoardStartResourceM483 *resource)
{
    if(!resource)return -1;
    return create(rom,layout,arena,saved,saved_bytes,pads,frame,out,resource,1,NULL);
}
/* Single-player ordinary active update. Do not bypass end/objective
 * or pause boundaries: M497 refuses any sweep other than branch4. */
int t64v_rom_single_frame_m519(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out)
{
    if(!rom || !layout || !pads || !frame || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {layout,sizeof(*layout)},{pads,64},{frame,sizeof(*frame)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       t64v_read_be16(frame->setup.scene+4)!=1)return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return -1;*n=*frame;
    T64VActiveSweepM496 sweep;T64VMatchTransitionM512 r={.branch=9};
    int rc=t64v_rom_score_sweep_m502(rom,&n->setup,&n->entry,&n->slot,layout,&n->worker,&n->audio,&sweep);
    if(!rc)rc=t64v_rom_active_return_m497(rom,&n->setup,&n->entry,&n->slot,&sweep,&n->finish);
    if(!rc)rc=finish(rom,n,pads,&r,0x800151B0U,NULL,NULL);
    if(!rc){*frame=*n;*out=r;}
    free(n);return rc;
}

int t64v_rom_single_end_return_m520(T64VRom *,T64VOriginalSetupStateM468 *,
    T64VOriginalUpdateHandlerEntry *,const T64VBoardCreateSlotM472 *,T64VBoardCreateFinishM479 *);
static int single_update(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t *saved,size_t saved_bytes,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VBoardStartResourceM483 *resource,T64VSingleEndM520 *out,int allow_active,T64VPadFeedM551 *feed)
{
    if(!rom || !layout || (!saved && saved_bytes) || !pads || !frame || !resource || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {layout,sizeof(*layout)},{saved,saved_bytes},{pads,64},{frame,sizeof(*frame)},
        {resource,sizeof(*resource)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       t64v_read_be16(frame->setup.scene+4)!=1)return -1;
    unsigned disposable=feed&&feed->disposable_frame;
    T64VMultiFrameM505 *n=disposable?frame:malloc(sizeof(*n));if(!n)return -1;
    if(!disposable)*n=*frame;
    T64VBoardStartResourceM483 a=*resource;
    T64VSingleEndM520 r={0};T64VMatchTransitionM512 transition={0};
    int rc=t64v_rom_score_sweep_m502(rom,&n->setup,&n->entry,&n->slot,layout,&n->worker,&n->audio,&r.sweep);
    if(rc)goto done;
    /* Use the actual completed sweep's branch, not a guessed board
     * precondition or a failed update as a control-flow signal.
     * M520 still rejects branch4; M545 accepts it atomically. */
    if(allow_active && r.sweep.branch==4){
        rc=t64v_rom_active_return_m497(rom,&n->setup,&n->entry,&n->slot,&r.sweep,&n->finish);
        if(!rc)rc=finish(rom,n,pads,&transition,0x800151B0U,NULL,feed);
        if(!rc){r.filtered_event=transition.filtered_event;r.next_pc=transition.next_pc;
            if(!disposable)*frame=*n;
        *resource=a;*out=r;}
        goto done;
    }
    uint8_t *s=n->setup.scene;
    unsigned mask=(uint16_t)t64v_read_be16(s+64),owner=0;
    rc=-1;
    if(!mask || mask>8U || (mask&(mask-1U)) || r.sweep.completed_mask!=mask ||
       r.sweep.completed_count!=1 || r.sweep.stop_pc!=0x8001434CU)goto done;
    while(!(mask&(1U<<owner)))owner++;
    uint8_t *b=n->slot.boards[owner];
    int mode=t64v_read_be16(b+0x2e8),cat=t64v_read_be16(b+0x2e6);
    if(mode<0 || mode>3 || cat<0 || cat>2 || mode!=t64v_read_be16(s+6))goto done;
    for(unsigned i=0;i<4;i++)t64v_write_be16(n->slot.boards[i]+0x324,0);
    if(r.sweep.branch==2 && r.sweep.call_ra==0x80015244U && t64v_read_be16(s+66)==(int)mask){
        /* 14828 compares signed target score against first live record. */
        int record=0;
        if(mode){
            size_t offset=32U+120U*(unsigned)cat+40U*(unsigned)mode;
            if(!saved || saved_bytes<offset+4U)goto done;
            record=(int32_t)t64v_read_be32(saved+offset)<(int32_t)t64v_read_be32(b+0x2d4);
        }
        if(!record)t64v_write_be16(b+0x8ea,5);
        r.result_selector=record?9U:10U;t64v_write_be16(s+8,120);
        n->setup.event|=0x200U;
    }else if(r.sweep.branch==3 && r.sweep.call_ra==0x800152D4U && !t64v_read_be16(s+66) && mode==2){
        /* 14520: (level + initial height)*1000, modulo word. */
        uint32_t bonus=(uint32_t)((int32_t)t64v_read_be16(b+0x32e)+(int32_t)t64v_read_be16(b+0x2f0))*1000U;
        t64v_write_be32(b+0x2dc,bonus);
        if(bonus){
            int notify;
            if(t64v_original_score_award_commit_m408(b,1,&n->setup.event,&notify)!=1)goto done;
            if(notify && t64v_original_score_global_status_notify_m409(n->audio.limit,
                &n->audio.records[0][0],sizeof(n->audio.records))<0)goto done;
        }
        r.result_selector=5;t64v_write_be16(s+8,1);n->setup.event|=0x100U;
    }else goto done;
    t64v_write_be16(s+30,4);t64v_write_be16(s+32,(int16_t)r.result_selector);
    if(t64v_original_scene4_mode_code((uint16_t)mask,t64v_read_be16(s+38),t64v_read_be16(s+20))>=0){
        T64VBoardStartResourceReportM483 old={0};
        if(t64v_original_old_resource_internal(&a,&old))goto done;
        r.resource_branch=old.branch;
    }
    memcpy(n->entry.parent.source_scene_be64,s,64);n->entry.source_stop_pc=0x80015580U;
    rc=t64v_rom_single_end_return_m520(rom,&n->setup,&n->entry,&n->slot,&n->finish);
    if(!rc)rc=finish(rom,n,pads,&transition,0x800153F4U,NULL,feed);
    if(!rc){r.filtered_event=transition.filtered_event;r.next_pc=transition.next_pc;
        if(!disposable)*frame=*n;
        *resource=a;*out=r;}
done:
    if(!disposable)free(n);
    return rc;
}

int t64v_rom_single_end_m520(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t *saved,size_t saved_bytes,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VBoardStartResourceM483 *resource,T64VSingleEndM520 *out)
{
    return single_update(rom,layout,saved,saved_bytes,pads,frame,resource,out,0,NULL);
}

int t64v_rom_single_active_m545(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t *saved,size_t saved_bytes,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VBoardStartResourceM483 *resource,T64VSingleEndM520 *out)
{
    return single_update(rom,layout,saved,saved_bytes,pads,frame,resource,out,1,NULL);
}

int t64v_rom_single_replay_m526(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out)
{
    return create(rom,layout,arena,saved,saved_bytes,pads,frame,out,NULL,2,NULL);
}
int t64v_rom_single_exit_return_m526(T64VRom *,T64VOriginalSetupStateM468 *,
    T64VOriginalUpdateHandlerEntry *,const T64VBoardCreateSlotM472 *,T64VBoardCreateFinishM479 *);
static int single_exit_feed(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out,T64VPadFeedM551 *feed)
{
    if(!rom || !pads || !frame || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{frame,sizeof(*frame)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       !rom->file || !rom->fully_verified ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       frame->worker.stop_pc!=0x80015528U || frame->entry.source_stop_pc!=0x80015528U ||
       frame->entry.parent.source_selected_pc!=0x80015528U ||
       !t64v_board_single_exit_scene(frame->setup.scene) ||
       memcmp(frame->setup.scene,frame->entry.parent.source_scene_be64,64))return -1;
    unsigned mask=(uint16_t)t64v_read_be16(frame->setup.scene+64),owner=0,active=0;
    while(!(mask&(1U<<owner)))owner++;
    for(unsigned i=0;i<4;i++){
        if(t64v_read_be16(frame->slot.boards[i]+0x324))return -1;
        if(frame->slot.boards[i][0x314])active|=1U<<i;
    }
    if(active!=mask || t64v_read_be16(frame->slot.boards[owner]+0x312)!=(int)owner)return -1;
    int rank=t64v_read_be16(frame->slot.boards[owner]+0x8ea);
    if(rank<0 || rank>5)return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return -1;*n=*frame;
    uint8_t *s=n->setup.scene,*g=s+72+64*owner;
    for(unsigned i=0;i<4;i++)n->slot.boards[i][0x315]=0;
    if(rank<5){
        t64v_write_be16(g,1);t64v_write_be16(g+2,81);
        t64v_write_be16(g+4,86+18*rank);t64v_write_be16(g+6,164);
        t64v_write_be16(g+8,17);g[22]=1;g[23]=(uint8_t)owner;
    }
    int leave=t64v_read_be16(s+8)<0 || (n->entry.parent.source_after_jal_register_a0&0x9000U);
    if(leave){
        t64v_write_be16(s+24,t64v_read_be16(s+20)+1);
        t64v_write_be16(s+44,0);t64v_write_be16(s+8,1800);
    }
    n->entry.source_stop_pc=0x80015580U;
    memcpy(n->entry.parent.source_scene_be64,s,64);
    T64VMatchTransitionM512 r={.branch=leave?12U:11U};
    int rc=t64v_rom_single_exit_return_m526(rom,&n->setup,&n->entry,&n->slot,&n->finish);
    if(!rc)rc=finish(rom,n,pads,&r,leave?0x8001FD18U:0x80015528U,NULL,feed);
    if(!rc){*frame=*n;*out=r;}
    free(n);return rc;
}

int t64v_rom_pause_return_m528(T64VRom *,T64VOriginalSetupStateM468 *,
    T64VOriginalUpdateHandlerEntry *,const T64VBoardCreateSlotM472 *,T64VBoardCreateFinishM479 *);
static int pause_frame(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out,int allow_quit,int multi,T64VPadFeedM551 *feed)
{
    if(!rom || !pads || !frame || !audio || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{frame,sizeof(*frame)},{audio,sizeof(*audio)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       (multi?!t64v_board_multi_pause_scene(frame->setup.scene):
        !t64v_board_pause_scene(frame->setup.scene)) ||
       frame->entry.source_handler_caller_ra!=0x80020570U)return -1;
    unsigned disposable=feed&&feed->disposable_frame;
    T64VMultiFrameM505 *n=disposable?frame:malloc(sizeof(*n));if(!n)return -1;
    if(!disposable)*n=*frame;
    T64VPauseAudioM528 a=*audio;T64VPauseM528 r={0};T64VMatchTransitionM512 tail={0};
    int rc=t64v_rom_board_selector3_m492(rom,&n->setup,&n->entry,&n->slot,&n->worker,&r.prefix);
    if(rc)goto done;
    uint8_t *s=n->setup.scene;int gain=-1;
    unsigned participants=0;
    for(unsigned i=0;i<4;i++)if(n->slot.boards[i][0x314])participants|=1U<<i;
    if(participants!=(uint16_t)t64v_read_be16(s+64)){rc=-1;goto done;}
    rc=-1;
    if(r.prefix.branch==2 && r.prefix.stop_pc==0x800257D0U){
        r.branch=1;gain=0;
    }else if(r.prefix.branch==1 && r.prefix.stop_pc==0x80013E0CU){
        int owner=t64v_read_be16(s+70)-1;
        if(owner<0 || owner>3 || !n->slot.boards[owner][0x314])goto done;
        unsigned flags=(uint16_t)t64v_read_be16(n->slot.boards[owner]+0x322);
        r.branch=2;
        if(flags&0x9000U){
            if(s[0x149]){
                if(!allow_quit)goto done;
                t64v_write_be16(s+70,0);
                t64v_write_be16(s+24,t64v_read_be16(s+20)+1);
                t64v_write_be16(s+44,1);t64v_write_be16(s+8,1800);
                t64v_write_be16(s+62,t64v_read_be16(n->slot.boards[owner]+0x312));
                n->setup.event|=0x800U;r.branch=4;
                if(t64v_original_scene4_mode_code((uint16_t)t64v_read_be16(s+64),
                    t64v_read_be16(s+38),t64v_read_be16(s+20))>=0){
                    T64VBoardStartResourceReportM483 old={0};
                    if(t64v_original_old_resource_internal(&a.resource,&old))goto done;
                }
            }else{
                t64v_write_be16(s+70,0);n->setup.event|=0x40U;gain=1;r.branch=3;
            }
        }else if(((flags&0x4000U)&&!s[0x149]) || (flags&0xc00U)){
            s[0x149]^=1;n->setup.event|=0x400U;
        }
        T64VOriginalResourceNonemptyTail m;
        if(t64v_menu_record_metrics(rom,0x80048004U,2,s[0x149],&m))goto done;
        uint8_t *g=s+72;int x=(int)((m.word0>>16)&0x7fffU)-1,y=(int)(m.word0&0x7fffU)-1;
        t64v_write_be16(g,1);t64v_write_be16(g+2,x);t64v_write_be16(g+4,y);
        t64v_write_be16(g+6,((m.word1>>16)&0x7fffU)+2);t64v_write_be16(g+8,(m.word1&0x7fffU)+2);
        t64v_write_be16(g+10,x-14);t64v_write_be16(g+12,y);g[22]=1;g[23]=(uint8_t)owner;g[24]=1;
    }else goto done;
    if(gain>=0){
        if(a.resource.selected_index>=14 || a.resource.object_address<0x80000000U ||
           a.resource.object_address>0x80800000U-84U ||
           a.queue.owner!=a.resource.object_address+72U)goto done;
        a.resource.resource=gain?a.resource.table[a.resource.selected_index]:0;
        t64v_write_be16(a.queue.message,10);t64v_write_be16(a.queue.message+4,a.resource.resource);
        uint32_t sp=n->entry.source_parent_sp_after_alloc;
        if(t64v_rom_pause_queue_m528(rom,&a.queue,sp,sp-(gain?104U:88U),&r.queue))goto done;
    }
    if(multi && r.branch==4){t64v_write_be16(s+64,0);t64v_write_be16(s+62,0);}
    n->entry.source_stop_pc=0x80015580U;memcpy(n->entry.parent.source_scene_be64,s,64);
    rc=t64v_rom_pause_return_m528(rom,&n->setup,&n->entry,&n->slot,&n->finish);
    if(!rc)rc=finish(rom,n,pads,&tail,r.branch==4?0x8001FD18U:0x800151B0U,NULL,feed);
    if(!rc){r.filtered_event=tail.filtered_event;r.next_pc=tail.next_pc;
        if(!disposable)*frame=*n;
        *audio=a;*out=r;}
done:
    if(!disposable)free(n);
    return rc;
}

int t64v_rom_session_pause_feed_m737(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VRoundAudioM510 *audio,T64VSingleTickM546 *out,
    int multi,int allow_quit,T64VPadFeedM551 *feed)
{
    T64VPauseAudioM528 pause={.resource=audio->resource,.queue=audio->queue};
    T64VPauseM528 report;
    uint32_t from=frame->worker.stop_pc;
    int rc=pause_frame(rom,pads,frame,&pause,&report,allow_quit,multi,feed);
    if(!rc){
        audio->resource=pause.resource;audio->queue=pause.queue;
        *out=(T64VSingleTickM546){from,report.next_pc,report.filtered_event,report.branch};
    }
    return rc;
}

/* The platform transaction owns the staged session. A rejoin that makes
 * everyone ready completes the outer worker before the next raw poll. */
int t64v_rom_rejoin_feed_m738(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out,T64VPadFeedM551 *feed)
{
    T64VMultiFrameM505 *f=session->frame;
    uint32_t pc=f->worker.stop_pc;
    T64VMatchTransitionM512 t;
    int rc;
    if(pc==0x80015104U){
        uint8_t saved[12+sizeof(session->save->working)]={0};
        memcpy(saved+12,session->save->working,sizeof(session->save->working));
        rc=create(rom,session->layout,session->arena,saved,sizeof(saved),pads,f,&t,
                  &session->audio->resource,0,feed);
        if(!rc)*out=(T64VSingleTickM546){pc,t.next_pc,t.filtered_event,t.branch};
        return rc;
    }
    if(pc!=0x8001FD18U)return -1;
    T64VOuterSetupM513 q;
    rc=t64v_read_be16(f->setup.scene+4)==1?
        t64v_rom_outer_join_switch_feed_m758(rom,pads,f,&q,feed):
        t64v_rom_outer_join_feed_m738(rom,pads,f,&q,feed);
    if(rc)return rc;
    if(q.action==T64V_OUTER_SETUP_JOIN_START){
        rc=start_transition(rom,pads,f,&q,&t,0,feed);
        if(rc)return rc;
        q.next_pc=t.next_pc;q.filtered_event=t.filtered_event;
    }else if(q.action!=T64V_OUTER_SETUP_JOIN_UPDATE&&q.action!=T64V_OUTER_SETUP_CANCEL&&
             q.action!=T64V_OUTER_SETUP_TIMEOUT)return -1;
    *out=(T64VSingleTickM546){pc,q.next_pc,q.filtered_event,q.action};
    return 0;
}

/* These compositions operate on the private M611 stage. M511's
 * partial confirmed result is never published to the owner. */
int t64v_rom_match_menu_feed_m741(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out,T64VPadFeedM551 *feed)
{
    T64VMultiFrameM505 *f=session->frame;
    uint32_t pc=f->worker.stop_pc;
    if(pc==0x80015510U){
        T64VFinalMenuM511 menu;
        int rc=t64v_rom_final_menu_feed_m741(rom,session->layout,pads,f,&menu,feed);
        if(rc)return rc;
        if(menu.branch==1){
            *out=(T64VSingleTickM546){pc,menu.next_pc,menu.filtered_event,menu.branch};
            return 0;
        }
        T64VMatchTransitionM512 t;
        rc=match_transition_feed(rom,pads,f,&menu,&t,feed);
        if(!rc)*out=(T64VSingleTickM546){pc,t.next_pc,t.filtered_event,t.branch};
        return rc;
    }
    if(pc==0x80015104U&&!t64v_board_join_start_scene(f->setup.scene,1)){
        uint8_t saved[12+sizeof(session->save->working)]={0};
        memcpy(saved+12,session->save->working,sizeof(session->save->working));
        T64VMatchTransitionM512 t;
        int rc=create(rom,session->layout,session->arena,saved,sizeof(saved),pads,f,&t,NULL,0,feed);
        if(!rc)*out=(T64VSingleTickM546){pc,t.next_pc,t.filtered_event,t.branch};
        return rc;
    }
    if(pc==0x8001FD18U&&!t64v_read_be16(f->setup.scene+44)){
        T64VOuterSetupM513 q;
        int rc=t64v_rom_outer_frame_feed_m551(rom,pads,f,&q,0,feed);
        if(rc)return rc;
        if(q.action!=T64V_OUTER_SETUP_SELECT&&q.action!=T64V_OUTER_SETUP_CONFIRM)return -1;
        *out=(T64VSingleTickM546){pc,q.next_pc,q.filtered_event,q.action};
        return 0;
    }
    return t64v_rom_rejoin_feed_m738(rom,pads,session,out,feed);
}

int t64v_rom_pause_m528(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out)
{
    return pause_frame(rom,pads,frame,audio,out,0,0,NULL);
}
int t64v_rom_pause_m529(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out)
{
    return pause_frame(rom,pads,frame,audio,out,1,0,NULL);
}

int t64v_rom_multi_pause_m530(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out)
{
    return pause_frame(rom,pads,frame,audio,out,0,1,NULL);
}

int t64v_rom_multi_pause_m531(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out)
{
    return pause_frame(rom,pads,frame,audio,out,1,1,NULL);
}

static int single_tick_feed(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out,T64VPadFeedM551 *feed)
{
    if(!rom || !pads || !session || !out || !session->frame ||
       !session->layout || !session->arena || !session->audio || !session->save)return -1;
    T64VMultiFrameM505 *f=session->frame;
    T64VBoardCreateLayoutM474 *l=session->layout;
    T64VBoardDisplayArenaM475 *arena=session->arena;
    T64VRoundAudioM510 *a=session->audio;
    T64VHighscoreSaveM524 *save=session->save;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{session,sizeof(*session)},{out,sizeof(*out)},{f,sizeof(*f)},
        {l,sizeof(*l)},{arena,sizeof(*arena)},{arena->bytes,arena->capacity},
        {a,sizeof(*a)},{save,sizeof(*save)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       !rom->file || !rom->fully_verified || arena->capacity<8 || arena->capacity>0x700U ||
       f->worker.stop_pc!=f->entry.source_stop_pc ||
       f->worker.stop_pc!=f->entry.parent.source_selected_pc ||
       !t64v_read_be16(f->setup.scene+64) ||
       (f->worker.stop_pc!=0x80015104U && t64v_read_be16(f->setup.scene+4)!=1))return -1;
    /* Original scoreboard base is 800DFA24; decoded image starts at
     * 800DFA30. These single-player calls only read mode1..3 records. */
    uint8_t saved[12+sizeof(save->working)]={0};
    memcpy(saved+12,save->working,sizeof(save->working));
    T64VSingleTickM546 r={.from_pc=f->worker.stop_pc};
    int rc=-1;
    switch(r.from_pc){
    case 0x80015104U:{
        T64VMatchTransitionM512 q;
        if(t64v_board_single_start_scene(f->setup.scene,1))
            rc=create(rom,l,arena,saved,sizeof(saved),pads,f,&q,&a->resource,1,feed);
        else if(t64v_read_be16(f->setup.scene+4)==1)
            rc=create(rom,l,arena,saved,sizeof(saved),pads,f,&q,NULL,2,feed);
        if(!rc){r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;r.branch=q.branch;}
        break;}
    case 0x80015130U:{
        T64VRoundRestartM509 q;
        rc=t64v_rom_objective_restart_feed_m551(rom,l,pads,f,&q,feed);
        if(!rc){r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;}
        break;}
    case 0x80015150U:{
        T64VRoundConfirmM510 q;
        rc=t64v_rom_round_start_feed_m551(rom,l,pads,f,a,&q,feed);
        if(!rc){r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;}
        break;}
    case 0x800151B0U:{
        /* Mirror the original selector3 prelude's pause decision:
         * already paused, or Start present in the decoded flags.
         * The respective native handler still validates the owner. */
        if(t64v_read_be16(f->setup.scene+70) ||
           (f->entry.parent.source_after_jal_register_a0&0x1000U)){
            rc=t64v_rom_session_pause_feed_m737(rom,pads,f,a,&r,0,1,feed);
        }else{
            T64VSingleEndM520 q;
            rc=single_update(rom,l,saved,sizeof(saved),pads,f,&a->resource,&q,1,feed);
            if(!rc){r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;r.branch=q.sweep.branch;}
        }
        break;}
    case 0x800153F4U:
    case 0x80015428U:
    case 0x800154ECU:{
        T64VResultCountdownM507 q;
        rc=t64v_rom_single_result_feed_m551(rom,l,pads,f,save,&q,feed);
        if(!rc){r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;r.branch=q.sweep.branch;}
        break;}
    case 0x80015510U:{
        T64VFinalMenuM511 q;
        rc=t64v_rom_single_retry_feed_m551(rom,l,pads,f,&q,feed);
        if(!rc){r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;r.branch=q.branch;}
        break;}
    case 0x80015528U:{
        T64VMatchTransitionM512 q;
        rc=single_exit_feed(rom,pads,f,&q,feed);
        if(!rc){r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;r.branch=q.branch;}
        break;}
    default:break;
    }
    if(!rc)*out=r;
    return rc;
}

int t64v_rom_single_session_feed_m551(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out,T64VPadFeedM551 *feed)
{
    if(!session || !session->frame)return -1;
    if(session->frame->worker.stop_pc!=0x8001FD18U)
        return single_tick_feed(rom,pads,session,out,feed);
    if(!rom || !pads || !out || !session->layout || !session->arena ||
       !session->audio || !session->save)return -1;
    T64VMultiFrameM505 *f=session->frame;
    T64VBoardDisplayArenaM475 *arena=session->arena;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{session,sizeof(*session)},{out,sizeof(*out)},{f,sizeof(*f)},
        {session->layout,sizeof(*session->layout)},{arena,sizeof(*arena)},
        {arena->bytes,arena->capacity},{session->audio,sizeof(*session->audio)},
        {session->save,sizeof(*session->save)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       !rom->file || !rom->fully_verified || arena->capacity<8 || arena->capacity>0x700U ||
       !t64v_board_postmatch_setup_scene(f->setup.scene))return -1;
    int stage=t64v_read_be16(f->setup.scene+44),cat=t64v_read_be16(f->setup.scene+40);
    if(stage<0 || stage>3 || cat<0 || cat>2 ||
       (stage && t64v_read_be16(f->setup.scene+46+2*cat)!=0))return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return -1;*n=*f;
    T64VOuterSetupM513 q;
    T64VSingleTickM546 r={.from_pc=0x8001FD18U};
    int rc=t64v_rom_outer_frame_feed_m551(rom,pads,n,&q,stage,feed);
    if(rc)goto done;
    r.branch=q.action;r.next_pc=q.next_pc;r.filtered_event=q.filtered_event;
    if(q.action==T64V_OUTER_SETUP_SINGLE_START){
        T64VMatchTransitionM512 t;
        rc=start_transition(rom,pads,n,&q,&t,1,feed);
        if(rc)goto done;
        r.next_pc=t.next_pc;r.filtered_event=t.filtered_event;
    }else if(q.next_pc==0x8001FD18U &&
       t64v_read_be16(n->setup.scene+44) &&
       t64v_read_be16(n->setup.scene+46+2*cat)!=0){
        /* Do not publish a multiplayer join state from this adapter. */
        rc=-1;goto done;
    }
    *f=*n;*out=r;
done:
    free(n);return rc;
}

int t64v_rom_single_exit_m526(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out)
{
    return single_exit_feed(rom,pads,frame,out,NULL);
}
int t64v_rom_single_tick_m546(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out)
{
    return single_tick_feed(rom,pads,session,out,NULL);
}
int t64v_rom_single_session_m547(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out)
{
    return t64v_rom_single_session_feed_m551(rom,pads,session,out,NULL);
}


/* Extended session entry: resource gates are explicit and only read by
 * phase4. The original session ABI and unsupported-phase guards remain. */
int t64v_rom_session_feed_m565(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,const T64VMainModeGatesM565 *gates,
    T64VSingleTickM546 *out,T64VPadFeedM551 *feed)
{
    if(!gates||!session||!session->frame||session->frame->worker.stop_pc!=0x8001FA70U)
        return t64v_rom_single_session_feed_m551(rom,pads,session,out,feed);
    if(!rom||!pads||!out||!session->layout||!session->arena||
       !session->audio||!session->save)return -1;
    T64VMultiFrameM505 *f=session->frame;
    T64VBoardDisplayArenaM475 *a=session->arena;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{session,sizeof(*session)},{gates,sizeof(*gates)},{out,sizeof(*out)},
        {f,sizeof(*f)},{session->layout,sizeof(*session->layout)},{a,sizeof(*a)},
        {a->bytes,a->capacity},{session->audio,sizeof(*session->audio)},{session->save,sizeof(*session->save)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0]))||
       a->capacity<8||a->capacity>0x700U)return -1;
    T64VOuterSetupM513 q;
    int rc=t64v_rom_main_mode_feed_m565(rom,pads,f,gates->pending,gates->busy,gates->mode,&q,feed);
    if(!rc)*out=(T64VSingleTickM546){.from_pc=0x8001FA70U,.next_pc=q.next_pc,
        .filtered_event=q.filtered_event,.branch=q.action};
    return rc;
}
