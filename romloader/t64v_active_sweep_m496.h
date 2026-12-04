#ifndef T64V_ACTIVE_SWEEP_M496_H
#define T64V_ACTIVE_SWEEP_M496_H
#include "t64v_state0_finish_m495.h"
/* Atomic normal selector3 sweep. Supports state0 and previously
 * completed state1/8/default paths. Stops at original caller's
 * multiplayer interaction, single-player completion or common tail. */
typedef struct {
    uint32_t stop_pc,completed_mask,completed_count,saved_flags;
    uint32_t branch,call_a0,call_ra,call_sp;
} T64VActiveSweepM496;
int t64v_rom_active_sweep_m496(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VActiveSweepM496 *out);
#endif
