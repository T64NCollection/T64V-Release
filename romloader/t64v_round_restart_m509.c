#include "t64v_round_restart_m509.h"
#include "t64v_board_active_normal_internal.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_pad_feed_m551_internal.h"
#include "t64v_board_create_grid_m476.h"
#include "t64v_board_create_loop_m477.h"
#include "t64v_drop_tables.h"
#include "t64v_board_confirm_m487.h"
#include "../src/recovered/drop_timing.h"
#include "../src/recovered/scoreboard_init_m410.h"
#include "../src/recovered/rng.h"
#include "../src/recovered/controller_inactive_reset.h"
#include <stdlib.h>
#include <string.h>
#define H(o) t64v_read_be16(b+(o))
#define W(o,v) t64v_write_be16(b+(o),(int16_t)(uint16_t)(v))
static int reset(T64VRom *rom,T64VMultiFrameM505 *n,T64VBoardCreateLayoutM474 *l,T64VRoundRestartM509 *r,int objective)
{
    T64VBoardCreateSlotM472 *q=&n->slot;
    T64VOriginalSetupStateM468 *s=&n->setup;
    T64VOriginalUpdateHandlerEntry *e=&n->entry;
    T64VDropTables tables;unsigned mask=0,count=0;
    int valid_scene = objective ? t64v_board_objective_restart_scene(s->scene,-1) :
                                  t64v_board_restart_scene(s->scene,-1);
    if(!valid_scene || e->source_stop_pc!=0x80015130U ||
       e->parent.source_selected_pc!=e->source_stop_pc || n->worker.stop_pc!=e->source_stop_pc ||
       q->index!=4 || q->stop_pc!=0x80012DB4U ||
       memcmp(s->scene,e->parent.source_scene_be64,64))return -1;
    for(unsigned i=0;i<4;i++){
        uint8_t *b=q->boards[i];uint32_t p=e->parent.source_player_addresses[i];
        if(p<0x80000000U || p>0x80800000U-2304U || (p&3U) ||
           H(0x312)!=(int16_t)i || b[0x314]!=e->parent.controller.player_status4[i] ||
           memcmp(b+0x320,e->parent.controller.player_words_be4[i],4))return -1;
        for(unsigned j=0;j<i;j++){uint32_t a=e->parent.source_player_addresses[j];if(p<a+2304U && a<p+2304U)return -1;}
        if(b[0x314]){mask|=1U<<i;count++;if(b[0x314]!=1 || H(0x324) ||
            (objective ? (H(0x2e6)!=0 || H(0x2e8)!=2) : H(0x2fe)>=3))return -1;}
    }
    if(mask!=(uint16_t)t64v_read_be16(s->scene+64) || count!=q->active_ordinal ||
       count!=(unsigned)t64v_read_be16(s->scene+4))return -1;
    int rc=t64v_drop_tables_load(rom,&tables);if(rc)return rc;
    uint32_t seed=t64v_rng_next_u16(&n->finish.global_seed);
    r->shared_seed=seed;r->active_mask=mask;
    unsigned ordinal=0;
    for(unsigned i=0;i<4;i++){
        uint8_t *b=q->boards[i];if(!b[0x314])continue;
        /* The original reset keeps the single-player high score and
         * copies it into the display field. Multiplayer clears both. */
        if(t64v_original_scoreboard_init_m410(b,0,(int16_t)count,NULL,0))return -1;
        if(t64v_original_board_progress_m473(b,2304,s->scene,360))return -1;
        const uint16_t zeros[]={0x338,0x33a,0x33e,0x346,0x2ea,0x2ec,0x304,0x308,
            0x2fa,0x30a,0x30c,0x8ec,0x316,0x318,0x31a};
        for(unsigned j=0;j<sizeof(zeros)/sizeof(zeros[0]);j++)W(zeros[j],0);
        if(t64v_original_controller_descriptor_clear(l->descriptors[i]))return -1;
        b[0x315]=1;t64v_write_be32(b+0x14,seed);t64v_write_be32(b+0x18,~seed);W(0x310,seed);
        W(0x2f6,3);W(0x2fc,2);b[0x32a]=0;b[0x32b]=0;W(0x324,1);
        W(0x326,t64v_drop_interval_for_mode(H(0x2e8),H(0x32e),tables.interval_mode0,tables.interval_other));
        /* Reuse bounded original 16ADC and preview generation. The slot
         * cursor is adapter metadata, restored after the physical loop. */
        q->index=i;q->active_ordinal=ordinal;q->current_board=e->parent.source_player_addresses[i];
        q->stop_pc=0x80012D64U;
        rc=t64v_rom_board_create_grid_m476(rom,q);if(rc)return rc;
        rc=t64v_rom_board_create_pieces_m477(rom,s,l,q);if(rc)return rc;
        ordinal++;
    }
    q->index=4;q->active_ordinal=count;q->stop_pc=0x80012DB4U;
    t64v_write_be16(s->scene+70,1);t64v_write_be16(s->scene+30,2);t64v_write_be16(s->scene+66,0);
    memcpy(e->parent.source_scene_be64,s->scene,64);e->source_stop_pc=0x80015580U;
    if (objective)
        return t64v_rom_objective_restart_return_m522(rom,s,e,q,&n->finish);
    return t64v_rom_round_restart_return_m509(rom,s,e,q,&n->finish);
}
static int finish(T64VRom *rom,T64VMultiFrameM505 *n,const uint8_t pads[64],T64VRoundRestartM509 *r,T64VPadFeedM551 *feed)
{
    T64VBoardStartTailM480 tail={.event_filter=n->worker.event_history};
    T64VBoardStartEventsM481 events;T64VBoardStartProducerM482 producer;
    int rc=t64v_original_board_start_tail_m480(&n->setup,&n->entry,&n->finish,&tail);if(rc)return rc;
    r->filtered_event=tail.event_after;
    rc=t64v_rom_board_start_events_m481(rom,&n->setup,&n->entry,&tail,&n->audio,&events);if(rc)return rc;
    rc=t64v_original_board_start_producer_m482(&n->setup,&n->entry,&n->slot,&events,&n->graph,&producer);if(rc)return rc;
    rc=t64v_pad_suffix_m611(feed,n->setup.scene,&n->finish.global_seed,&n->finish.global_800dd554);if(rc)return rc;
    rc=t64v_pad_feed_m551(n->setup.input,pads,feed);if(rc)return rc;
    rc=t64v_rom_board_next_worker_m485(rom,&n->setup,&n->entry,&n->slot,&producer,&n->graph,&n->worker);if(rc)return rc;
    r->next_pc=n->worker.stop_pc;return r->next_pc==0x80015150U?0:-1;
}
static int frame_common(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,T64VBoardCreateLayoutM474 *write,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out,int objective,T64VPadFeedM551 *feed)
{
    if(!rom || !layout || !pads || !frame || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{layout,sizeof(*layout)},
        {pads,64},{frame,sizeof(*frame)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U)return -1;
    unsigned disposable=feed&&feed->disposable_frame&&!write;
    T64VMultiFrameM505 *n=disposable?frame:malloc(sizeof(*n));if(!n)return -1;
    if(!disposable)*n=*frame;
    T64VBoardCreateLayoutM474 l=*layout;T64VRoundRestartM509 r={0};int rc;
    if(write)rc=reset(rom,n,&l,&r,objective);
    else {
        T64VBoardSelector2M486 sweep;T64VBoardConfirmM487 confirm;T64VBoardStartResourceM483 unused={0};
        rc=t64v_rom_board_selector2_m486(rom,&n->setup,&n->entry,&n->slot,&l,&n->worker,&sweep);
        if(!rc && (sweep.saved_flags&0x9000U))rc=-1;
        if(!rc)rc=t64v_original_board_confirm_m487(&n->setup,&n->entry,&sweep,&unused,&confirm);
        if(!rc)rc=t64v_rom_board_wait_finish_m488(rom,&n->setup,&n->entry,&n->slot,&n->finish);
    }
    if(!rc)rc=finish(rom,n,pads,&r,feed);
    if(!rc){if(!disposable)*frame=*n;
        if(write)*write=l;
        *out=r;}
    if(!disposable)free(n);
    return rc;
}
int t64v_rom_round_restart_feed_m740(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out,T64VPadFeedM551 *feed)
{
    return frame_common(rom,layout,layout,pads,frame,out,0,feed);
}
int t64v_rom_round_restart_m509(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out)
{
    return t64v_rom_round_restart_feed_m740(rom,layout,pads,frame,out,NULL);
}
int t64v_rom_objective_restart_m522(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out)
{
    return frame_common(rom,layout,layout,pads,frame,out,1,NULL);
}
int t64v_rom_round_wait_m509(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out)
{
    return frame_common(rom,layout,NULL,pads,frame,out,0,NULL);
}
#undef H
#undef W

int t64v_rom_round_wait_feed_m551(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out,T64VPadFeedM551 *feed)
{
    return frame_common(rom,layout,NULL,pads,frame,out,0,feed);
}
int t64v_rom_objective_restart_feed_m551(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out,T64VPadFeedM551 *feed)
{
    return frame_common(rom,layout,layout,pads,frame,out,1,feed);
}
