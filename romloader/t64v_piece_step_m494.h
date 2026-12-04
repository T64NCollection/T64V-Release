#ifndef T64V_PIECE_STEP_M494_H
#define T64V_PIECE_STEP_M494_H
#include "t64v_board_state_m493.h"
/* Original state0 piece step, returns at 800134D8. No state0
 * post-step branch or later board callback is executed here. */
typedef struct {
    uint32_t stop_pc,helper_calls,return_sp,return_ra;
} T64VPieceStepM494;
int t64v_rom_piece_step_m494(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardStateM493 *current,T64VPieceStepM494 *out);
#endif
