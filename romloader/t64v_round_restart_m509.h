#ifndef T64V_ROUND_RESTART_M509_H
#define T64V_ROUND_RESTART_M509_H
#include "t64v_round_decision_m508.h"
typedef struct {
    uint32_t shared_seed,active_mask,filtered_event,next_pc;
} T64VRoundRestartM509;
int t64v_rom_round_restart_return_m509(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish);
/* Atomic original selector1 reset, live descriptor reset and next wait
 * dispatch. No new display lists or match setup. */
int t64v_rom_round_restart_m509(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out);
/* Original unconfirmed selector2 update, then next wait dispatch. */
int t64v_rom_round_wait_m509(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out);
/* Original selector1 reset after a single-player B-Type objective.
 * Reads the newly advanced settings and preserves the cumulative score. */
int t64v_rom_objective_restart_m522(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundRestartM509 *out);
int t64v_rom_objective_restart_return_m522(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish);
#endif
