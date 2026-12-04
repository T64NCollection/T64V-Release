#ifndef T64V_BOARD_SELECTOR2_M486_H
#define T64V_BOARD_SELECTOR2_M486_H
#include "t64v_board_next_worker_m485.h"
/* Actual selector2 JAL and four-player epilogue sweep. The 44-byte
 * runtime Bio descriptors are live caller-owned RAM. Stop at entry of
 * 8001D588 call on confirm, otherwise at common tail 80015558.
 * Does not execute gameplay physics or the audio transition. */
typedef struct {
    uint32_t active_calls,stop_pc,saved_flags;
} T64VBoardSelector2M486;
int t64v_rom_board_selector2_m486(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardNextWorkerM485 *worker,T64VBoardSelector2M486 *out);
#endif
