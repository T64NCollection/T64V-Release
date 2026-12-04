#ifndef T64V_ACTIVE_RETURN_M497_H
#define T64V_ACTIVE_RETURN_M497_H
#include "t64v_active_sweep_m496.h"
/* Normal single-player sweep return only, same scene, no end
 * transition. Carry live RNG and selected global in result. */
int t64v_rom_active_return_m497(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VActiveSweepM496 *sweep,
    T64VBoardCreateFinishM479 *result);
#endif
