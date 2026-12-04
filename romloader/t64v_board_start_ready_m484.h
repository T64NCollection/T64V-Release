#ifndef T64V_BOARD_START_READY_M484_H
#define T64V_BOARD_START_READY_M484_H
#include "t64v_board_create_loop_m477.h"
#include "../src/recovered/scene_ready_update_m470.h"
/* First original gameplay handler after the separate M469 latch.
 * Calls actual PREPARE and UPDATE entry; publishes player input words
 * to the SAME records consumed by M471/M477. Token is live 800C82A4.
 * Caller supplies verified owner-ROM table and a fresh original event.
 * Stops before original UPDATE case zero; does not schedule frames. */
typedef struct {
    uint32_t dispatch_token,prepare_calls,stop_pc;
} T64VBoardStartReadyM484;
int t64v_original_board_start_ready_m484(
    T64VOriginalSetupStateM468 *setup,
    const T64VOriginalSetupWorkerReportM469 *worker,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    T64VBoardStartReadyM484 *out);
#endif
