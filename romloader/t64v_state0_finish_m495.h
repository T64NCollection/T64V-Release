#ifndef T64V_STATE0_FINISH_M495_H
#define T64V_STATE0_FINISH_M495_H
#include "t64v_piece_step_m494.h"
/* Completes actual state0 post-movement path. Output is next
 * active board dispatch or sweep return; no repeated prelude.
 * Prefix and piece reports must be the latest live callback. */
int t64v_rom_state0_finish_m495(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardStateM493 *prefix,const T64VPieceStepM494 *piece,
    T64VBoardStateM493 *out);
#endif
