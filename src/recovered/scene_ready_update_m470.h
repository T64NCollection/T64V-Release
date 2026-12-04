#ifndef T64V_ORIGINAL_READY_UPDATE_M470_H
#define T64V_ORIGINAL_READY_UPDATE_M470_H
#include "scene_setup_worker_m469.h"
#include "scene_update_handler_entry.h"
/* A separate caller-scheduled UPDATE entry after M469 worker latch.
 * setup owns the current full scene and pad RAM; caller may refresh pads
 * before UPDATE. entry supplies live player addresses/status/words, stack
 * and authenticated owner-ROM jump table, not fabricated board state.
 * Its redundant scene/pad views are overwritten from setup before M114.
 * On success publish both views; stop BEFORE selected UPDATE case.
 * No scheduler, board allocation, or subsequent UPDATE execution.
 * Returns -1 with both objects unchanged on invalid/alias input. */
int t64v_original_ready_update_m470(
    T64VOriginalSetupStateM468 *setup,
    const T64VOriginalSetupWorkerReportM469 *worker,
    T64VOriginalUpdateHandlerEntry *entry);
#endif
