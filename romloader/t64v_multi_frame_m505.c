#include "t64v_session_feed_m551_internal.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_multi_winner_m506.h"
#include <stdlib.h>
#include <string.h>

int t64v_rom_multi_play_feed_m739(T64VRom *rom, const T64VBoardCreateLayoutM474 *layout,
    const T64VMultiStackM505 *stack, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VMultiFrameReportM505 *report,
    T64VBoardStartResourceM483 *resource, T64VPadFeedM551 *feed)
{
    if (!rom || !layout || !stack || !next_pads || !frame || !report)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {rom, sizeof(*rom)}, {rom->cache, rom->cache_size}, {layout, sizeof(*layout)},
        {stack, sizeof(*stack)}, {next_pads, 64}, {frame, sizeof(*frame)}, {report, sizeof(*report)},
        {resource, resource ? sizeof(*resource) : 0}
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof(regions) / sizeof(regions[0])) ||
        frame->entry.source_handler_caller_ra != 0x80020570U)
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    /* The presenter already stages the frame. Fixed-input callers still
     * need a private copy if a later encode, poll or decode fails. */
    int disposable = feed && feed->disposable_frame;
    T64VMultiFrameM505 *next = disposable ? frame : malloc(sizeof(*next));
    if (!next)
        return T64V_ROM_ERR_MEMORY;
    if (!disposable)
        *next = *frame;
    T64VActiveSweepM496 sweep;
    T64VMultiFrameReportM505 out = {0};
    /* Original worker 204F0/20524 sets S1 to 800469C4. Its board
     * sweep saves S1 at parent SP-8 (13BD0), replacing the old V1
     * spill on every activation. The two lower words are caller RAM. */
    out.stack_after_interaction = (T64VMultiScratchM504){
        stack->saved_a0, stack->saved_t4, 0x800469C4U
    };
    int rc = t64v_rom_score_sweep_m502(rom, &next->setup, &next->entry,
        &next->slot, layout, &next->worker, &next->audio, &sweep);
    if (rc) goto done;
    rc = t64v_original_multi_interaction_m504(&next->setup, &next->entry, &next->slot,
        &sweep, &out.stack_after_interaction, &out.interaction);
    if (rc) goto done;
    T64VBoardStartResourceM483 winner_audio;
    if (out.interaction.branch == 2) {
        if (!resource) {
            rc = T64V_ROM_ERR_PARAM;
            goto done;
        }
        T64VMultiWinnerM506 winner;
        winner_audio = *resource;
        rc = t64v_original_multi_winner_m506(&next->setup, &next->entry, &next->slot,
            &out.interaction, &winner_audio, &winner);
        if (!rc)
            rc = t64v_rom_multi_winner_return_m506(rom, &next->setup, &next->entry,
                &next->slot, &winner, &next->finish);
    } else {
        rc = t64v_rom_multi_return_m505(rom, &next->setup, &next->entry,
            &next->slot, &sweep, &out.interaction, &next->finish);
    }
    if (rc) goto done;
    T64VBoardStartTailM480 tail = {.event_filter = next->worker.event_history};
    rc = t64v_original_board_start_tail_m480(&next->setup, &next->entry, &next->finish, &tail);
    if (rc) goto done;
    out.filtered_event = tail.event_after;
    T64VBoardStartEventsM481 events;
    rc = t64v_rom_board_start_events_m481(rom, &next->setup, &next->entry,
        &tail, &next->audio, &events);
    if (rc) goto done;
    T64VBoardStartProducerM482 produced;
    rc = t64v_original_board_start_producer_m482(&next->setup, &next->entry,
        &next->slot, &events, &next->graph, &produced);
    if (rc) goto done;
    rc = t64v_pad_suffix_m611(feed, next->setup.scene, &next->finish.global_seed,
        &next->finish.global_800dd554);
    if (rc) goto done;
    rc = t64v_pad_feed_m551(next->setup.input, next_pads, feed);
    if (rc) goto done;
    rc = t64v_rom_board_next_worker_m485(rom, &next->setup, &next->entry,
        &next->slot, &produced, &next->graph, &next->worker);
    if (!rc) {
        if (out.interaction.branch == 2)
            *resource = winner_audio;
        if (!disposable)
            *frame = *next;
        *report = out;
    }
done:
    if (!disposable)
        free(next);
    return rc;
}

int t64v_rom_multi_frame_feed_m736(T64VRom *rom, const T64VBoardCreateLayoutM474 *layout,
    const T64VMultiStackM505 *stack, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VMultiFrameReportM505 *report, T64VPadFeedM551 *feed)
{
    return t64v_rom_multi_play_feed_m739(rom, layout, stack, next_pads, frame, report, NULL, feed);
}

int t64v_rom_multi_frame_m505(T64VRom *rom, const T64VBoardCreateLayoutM474 *layout,
    const T64VMultiStackM505 *stack, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VMultiFrameReportM505 *report)
{
    return t64v_rom_multi_frame_feed_m736(rom,layout,stack,next_pads,frame,report,NULL);
}
