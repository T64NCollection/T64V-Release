#include "t64v_round_confirm_m510.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_session_feed_m551_internal.h"
#include "../src/recovered/scene_update_controller_copy.h"
#include <stdlib.h>
#include <string.h>
static int confirm_feed(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundAudioM510 *audio,
    T64VRoundConfirmM510 *out,T64VPadFeedM551 *feed)
{
    if(feed&&feed->ready_stage)*feed->ready_stage=2;
    if(!rom || !layout || !pads || !frame || !audio || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {layout,sizeof(*layout)},{pads,64},{frame,sizeof(*frame)},{audio,sizeof(*audio)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       frame->audio.disabled!=audio->loader.disabled || !audio->loader.disabled ||
       !(frame->entry.parent.source_after_jal_register_a0&0x9000U))return -1;
    unsigned disposable=feed&&feed->disposable_frame;
    T64VMultiFrameM505 *n=disposable?frame:malloc(sizeof(*n));if(!n)return -1;
    if(!disposable)*n=*frame;
    T64VRoundAudioM510 a=*audio;T64VRoundConfirmM510 r={0};
    T64VBoardSelector2M486 sweep;
    T64VBoardStartTailM480 tail={.event_filter=n->worker.event_history};
    T64VBoardStartEventsM481 events;T64VBoardStartProducerM482 producer;
    if(feed&&feed->ready_stage)*feed->ready_stage=3;
    int rc=t64v_rom_board_selector2_m486(rom,&n->setup,&n->entry,&n->slot,layout,&n->worker,&sweep);
    if(rc)goto done;
    if(feed&&feed->ready_stage)*feed->ready_stage=4;
    rc=t64v_original_board_confirm_m487(&n->setup,&n->entry,&sweep,&a.resource,&r.confirm);
    if(rc)goto done;
    t64v_write_be16(a.queue.message,r.confirm.message_type);
    t64v_write_be16(a.queue.message+4,r.confirm.message_value);
    if(feed&&feed->ready_stage)*feed->ready_stage=5;
    rc=t64v_rom_audio_queue_m489(rom,&n->setup,&n->entry,&r.confirm,&a.queue,&r.queue);
    if(rc)goto done;
    if(r.confirm.mode_code<0){
        if(feed&&feed->ready_stage)*feed->ready_stage=7;
        rc=t64v_rom_board_silent_finish_m721(rom,&n->setup,&n->entry,&n->slot,&r.confirm,&r.queue,&n->finish);
    }else{
        if(feed&&feed->ready_stage)*feed->ready_stage=6;
        rc=t64v_original_audio_resource_m490(&n->setup,&n->entry,&r.confirm,&r.queue,&a.resource,&a.loader,&r.loader);
        if(rc)goto done;
        if(feed&&feed->ready_stage)*feed->ready_stage=7;
        rc=t64v_rom_board_confirmed_finish_m491(rom,&n->setup,&n->entry,&n->slot,&r.loader,&n->finish);
    }
    if(rc)goto done;
    if(feed&&feed->ready_stage)*feed->ready_stage=8;
    rc=t64v_original_board_start_tail_m480(&n->setup,&n->entry,&n->finish,&tail);if(rc)goto done;
    r.filtered_event=tail.event_after;
    if(feed&&feed->ready_stage)*feed->ready_stage=9;
    rc=t64v_rom_board_start_events_m481(rom,&n->setup,&n->entry,&tail,&n->audio,&events);if(rc)goto done;
    if(feed&&feed->ready_stage)*feed->ready_stage=10;
    rc=t64v_original_board_start_producer_m482(&n->setup,&n->entry,&n->slot,&events,&n->graph,&producer);if(rc)goto done;
    if(feed&&feed->ready_stage)*feed->ready_stage=11;
    rc=t64v_pad_suffix_m611(feed,n->setup.scene,&n->finish.global_seed,&n->finish.global_800dd554);if(rc)goto done;
    if(feed&&feed->ready_stage)*feed->ready_stage=12;
    rc=t64v_pad_feed_m551(n->setup.input,pads,feed);if(rc)goto done;
    if(feed&&feed->ready_stage)*feed->ready_stage=13;
    rc=t64v_rom_board_next_worker_m485(rom,&n->setup,&n->entry,&n->slot,&producer,&n->graph,&n->worker);if(rc)goto done;
    if(feed&&feed->ready_stage)*feed->ready_stage=14;
    r.next_pc=n->worker.stop_pc;
    if(r.next_pc!=0x800151B0U){rc=-1;goto done;}
    if(!disposable)*frame=*n;
        *audio=a;*out=r;
done:
    if(!disposable)free(n);
    return rc;
}

int t64v_rom_round_start_feed_m551(T64VRom *rom, const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64], T64VMultiFrameM505 *frame, T64VRoundAudioM510 *audio,
    T64VRoundConfirmM510 *out,T64VPadFeedM551 *feed)
{
    if(feed&&feed->ready_stage)*feed->ready_stage=1;
    if (!frame || !out || !rom || !layout || !pads) return T64V_ROM_ERR_PARAM;
    /* The dispatcher's raw OR also sees an unjoined fourth pad. The
     * UPDATE copy restricts its returned button word to active boards. */
    const T64VOriginalUpdateControllerCopy *saved = &frame->entry.parent.controller;
    T64VOriginalUpdateControllerCopy decoded = *saved;
    if (memcmp(decoded.controller_input64, frame->setup.input, sizeof(decoded.controller_input64)) ||
        t64v_original_scene_update_controller_copy(&decoded) ||
        memcmp(decoded.player_words_be4, saved->player_words_be4, sizeof(decoded.player_words_be4)) ||
        decoded.source_return_v1 != frame->entry.parent.source_after_jal_register_a0)
        return T64V_ROM_ERR_PARAM;
    if (decoded.source_return_v1 & 0x9000U)
        return confirm_feed(rom, layout, pads, frame, audio, out,feed);

    const T64VBoardBuffer regions[] = {
        {rom, sizeof(*rom)}, {rom->cache, rom->cache_size}, {layout, sizeof(*layout)},
        {pads, 64}, {frame, sizeof(*frame)}, {audio, audio ? sizeof(*audio) : 0},
        {out, sizeof(*out)}
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof(regions) / sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    if(feed&&feed->ready_stage)*feed->ready_stage=15;
    T64VRoundRestartM509 wait;
    int rc = t64v_rom_round_wait_feed_m551(rom, layout, pads, frame, &wait,feed);
    if (rc) return rc;
    *out = (T64VRoundConfirmM510){.filtered_event = wait.filtered_event, .next_pc = wait.next_pc};
    return 0;
}

int t64v_rom_round_confirm_m510(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundAudioM510 *audio,
    T64VRoundConfirmM510 *out)
{
    return confirm_feed(rom,layout,pads,frame,audio,out,NULL);
}
int t64v_rom_round_start_m517(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundAudioM510 *audio,
    T64VRoundConfirmM510 *out)
{
    return t64v_rom_round_start_feed_m551(rom,layout,pads,frame,audio,out,NULL);
}
