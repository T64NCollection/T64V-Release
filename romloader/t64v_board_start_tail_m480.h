#ifndef T64V_BOARD_START_TAIL_M480_H
#define T64V_BOARD_START_TAIL_M480_H
#include "t64v_board_create_finish_m479.h"
/* Original post-UPDATE scene5/7/9 handler and common event gate.
 * Source event_filter is live RAM 800469C8, not a ROM default.
 * Stop at 20330 (pending events) or 20384 (no pending events).
 * Does not consume external event callbacks, schedule worker or
 * advance board physics. M479 seed/global remain caller-owned. */
typedef struct {
    uint32_t event_filter;
    uint32_t transition_calls,stop_pc,event_after;
    uint32_t event_a3,event_v1,event_a0;
} T64VBoardStartTailM480;
/* Shared dispatcher tail at 202D8, once the caller has finished its scene body. */
void t64v_original_dispatch_event_gate(T64VOriginalSetupStateM468 *state,
    T64VBoardStartTailM480 *tail);
int t64v_original_board_start_tail_m480(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateFinishM479 *finish,T64VBoardStartTailM480 *tail);
#endif
