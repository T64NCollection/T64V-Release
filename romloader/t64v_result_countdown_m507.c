#include "t64v_result_countdown_m507.h"
#include "t64v_round_decision_m508.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_pad_feed_m551_internal.h"
#include "t64v_board_active_normal_internal.h"
#include <stdlib.h>
#include <string.h>

typedef int ResultSweep(T64VRom *, T64VOriginalSetupStateM468 *, T64VOriginalUpdateHandlerEntry *,
    T64VBoardCreateSlotM472 *, const T64VBoardCreateLayoutM474 *, const T64VBoardNextWorkerM485 *,
    T64VBoardStartAudioM481 *, T64VActiveSweepM496 *);
typedef int ResultReturn(T64VRom *, T64VOriginalSetupStateM468 *, T64VOriginalUpdateHandlerEntry *,
    const T64VBoardCreateSlotM472 *, const T64VActiveSweepM496 *, T64VBoardCreateFinishM479 *);

static int frame_common(T64VRom *rom, const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64], T64VMultiFrameM505 *frame, T64VResultCountdownM507 *out,
    ResultSweep *sweep, ResultReturn *finish,T64VHighscoreSaveM524 *save,T64VPadFeedM551 *feed)
{
    if (!rom || !layout || !pads || !frame || !out) return -1;
    const T64VBoardBuffer regions[] = {
        {rom,sizeof(*rom)}, {rom->cache,rom->cache_size}, {layout,sizeof(*layout)},
        {pads,64}, {frame,sizeof(*frame)}, {out,sizeof(*out)}, {save,save?sizeof(*save):0}
    };
    if (!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
        frame->entry.source_handler_caller_ra != 0x80020570U) return -1;
    for (unsigned i = 0; i < 4; ++i)
        if (t64v_read_be16(frame->slot.boards[i]+0x324)) return -1;

    T64VMultiFrameM505 *next = malloc(sizeof(*next));
    if (!next) return -1;
    *next = *frame;
    T64VResultCountdownM507 report = {0};
    T64VBoardStartTailM480 tail = {.event_filter = next->worker.event_history};
    T64VBoardStartEventsM481 events;
    T64VBoardStartProducerM482 producer;
    T64VHighscoreSaveM524 staged_save;if(save)staged_save=*save;
    int rc = save?t64v_rom_highscore_sweep_m524(rom,&next->setup,&next->entry,&next->slot,layout,
        &next->worker,&next->audio,&report.sweep,&staged_save):sweep(rom,&next->setup,&next->entry,&next->slot,layout,&next->worker,
        &next->audio,&report.sweep);
    if (rc) goto done;
    rc = finish(rom,&next->setup,&next->entry,&next->slot,&report.sweep,&next->finish);
    if (rc) goto done;
    rc = t64v_original_board_start_tail_m480(&next->setup,&next->entry,&next->finish,&tail);
    if (rc) goto done;
    report.filtered_event = tail.event_after;
    rc = t64v_rom_board_start_events_m481(rom,&next->setup,&next->entry,&tail,&next->audio,&events);
    if (rc) goto done;
    rc = t64v_original_board_start_producer_m482(&next->setup,&next->entry,&next->slot,&events,
        &next->graph,&producer);
    if (rc) goto done;
    rc=t64v_pad_suffix_m611(feed,next->setup.scene,&next->finish.global_seed,&next->finish.global_800dd554);if(rc)goto done;
    rc=t64v_pad_feed_m551(next->setup.input,pads,feed);if(rc)goto done;
    /* The path-specific return validates the queued selector. The worker
     * checks its target against the verified cartridge dispatch table. */
    rc = t64v_rom_board_next_worker_m485(rom,&next->setup,&next->entry,&next->slot,
        &producer,&next->graph,&next->worker);
    if (!rc) {
        report.next_pc = next->worker.stop_pc;
        if(save)*save=staged_save;
        *frame = *next;
        *out = report;
    }
done:
    free(next);
    return rc;
}

int t64v_rom_multi_result_feed_m739(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out,T64VPadFeedM551 *feed)
{
    return frame_common(rom,layout,pads,frame,out,t64v_rom_result_sweep_m507,t64v_rom_result_return_m507,NULL,feed);
}
int t64v_rom_result_countdown_m507(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out)
{
    return t64v_rom_multi_result_feed_m739(rom,layout,pads,frame,out,NULL);
}
int t64v_rom_round_decision_feed_m740(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out,T64VPadFeedM551 *feed)
{
    return frame_common(rom,layout,pads,frame,out,t64v_rom_round_sweep_m508,t64v_rom_round_return_m508,NULL,feed);
}
int t64v_rom_round_decision_m508(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out)
{
    return t64v_rom_round_decision_feed_m740(rom,layout,pads,frame,out,NULL);
}
int t64v_rom_single_countdown_m521(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out)
{
    return frame_common(rom,layout,pads,frame,out,t64v_rom_single_countdown_sweep_m521,
        t64v_rom_single_countdown_return_m521,NULL,NULL);
}
int t64v_rom_single_objective_m522(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out)
{
    return frame_common(rom,layout,pads,frame,out,t64v_rom_objective_sweep_m522,
        t64v_rom_objective_return_m522,NULL,NULL);
}

int t64v_rom_highscore_frame_m523(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out)
{
    return frame_common(rom,layout,pads,frame,out,t64v_rom_highscore_sweep_m523,
        t64v_rom_highscore_return_m523,NULL,NULL);
}

int t64v_rom_highscore_frame_m524(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VHighscoreSaveM524 *save,
    T64VResultCountdownM507 *out)
{
    if(!save)return -1;
    return frame_common(rom,layout,pads,frame,out,t64v_rom_highscore_sweep_m523,
        t64v_rom_highscore_return_m523,save,NULL);
}

int t64v_rom_single_result_feed_m551(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VHighscoreSaveM524 *save,
    T64VResultCountdownM507 *out,T64VPadFeedM551 *feed)
{
    switch(frame->worker.stop_pc){
    case 0x800153F4U:return frame_common(rom,layout,pads,frame,out,
        t64v_rom_single_countdown_sweep_m521,t64v_rom_single_countdown_return_m521,NULL,feed);
    case 0x80015428U:return frame_common(rom,layout,pads,frame,out,
        t64v_rom_objective_sweep_m522,t64v_rom_objective_return_m522,NULL,feed);
    case 0x800154ECU:if(save)return frame_common(rom,layout,pads,frame,out,
        t64v_rom_highscore_sweep_m523,t64v_rom_highscore_return_m523,save,feed);
    }
    return -1;
}
