#ifndef T64V_BOARD_STATE_M493_H
#define T64V_BOARD_STATE_M493_H
#include "t64v_board_selector3_m492.h"
/* Advance one dispatched board. State0 -> real step call, state1
 * lock/smoothing, state4/5/6/7 entry delay/garbage, state8 grid advance,
 * invalid-state epilogue.
 * Completed callback resumes the original sweep to next dispatch
 * or caller 800151F8. Other state bodies deliberately refused. */
typedef struct {
    T64VBoardSelector3M492 next;
    uint32_t completed,step_a1,step_ra,saved_y,phase_valid,phase_value;
} T64VBoardStateM493;
int t64v_rom_board_state_m493(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardSelector3M492 *current,T64VBoardStateM493 *out);
#endif
