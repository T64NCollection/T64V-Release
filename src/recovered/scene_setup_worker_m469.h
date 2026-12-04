#ifndef T64V_ORIGINAL_SETUP_WORKER_M469_H
#define T64V_ORIGINAL_SETUP_WORKER_M469_H
#include "scene_setup_active_m468.h"
#include <stdint.h>

/* M469: distinct original N64 scene-worker event after completed
 * M468 stage3 ACTIVE, when M467 has queued requested scene5/7/9.
 *
 * Reuses ORIGINAL source M299 PC0x8001F5D8..0x8001F62C,
 * already independently verified against genuine original MIPS.
 * Copies source scene+20/+22 and original submode+68/+70 WITHOUT
 * altering any other caller-owned 360 scene / 64 input / 256 prep
 * bytes or original event. Source READY handler 0x80020114 is only
 * a potential subsequent dispatcher, NOT invoked here.
 *
 * Caller must supply completed stage3 M468 output and schedule this
 * function at a distinct worker event. We do NOT synthesize time,
 * enter the scene5/7/9 UPDATE handler, initialize any game board,
 * or touch the live Vita device.
 */
typedef struct {
    int16_t active_before;
    int16_t queued_before;
    int16_t requested_before;
    int16_t previous_active_after;
    int16_t active_after;
    int16_t submode_previous_before;
    int16_t submode_requested_before;
    int16_t submode_previous_after;
    int16_t submode_requested_after;
    unsigned original_worker_latched;
} T64VOriginalSetupWorkerReportM469;

/* 0 on success; -1 on invalid, duplicate, stale or aliased input.
 * Published full state and report are failure atomic.
 * Original M299 itself has no such native safety guards.
 */
int t64v_original_setup_worker_latch_m469(
    T64VOriginalSetupStateM468 *state,
    const T64VOriginalSetupResultM468 *completed_stage3,
    T64VOriginalSetupWorkerReportM469 *out);
#endif
