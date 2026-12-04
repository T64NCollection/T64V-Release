#ifndef T64V_BOARD_NEXT_WORKER_M485_H
#define T64V_BOARD_NEXT_WORKER_M485_H
#include "t64v_board_start_ready_m484.h"
#include "t64v_board_start_producer_m482.h"
/* Original next dispatcher decode through UPDATE selector2. Fresh pads
 * supplied in setup.input; prior producer buffers are authoritative.
 * Preserves board storage beyond the original 2292-byte transfer.
 * Does not run the worker clock, selector2 body, RNG or audio. */
typedef struct {
    uint32_t event_history,flags_or,counters_sum,dispatch_token,stop_pc;
} T64VBoardNextWorkerM485;
int t64v_rom_board_next_worker_m485(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardStartProducerM482 *prior,
    T64VOriginalSceneDispatchComposed *frame,T64VBoardNextWorkerM485 *out);
#endif
