#ifndef T64V_ROUND_DECISION_M508_H
#define T64V_ROUND_DECISION_M508_H
#include "t64v_result_countdown_m507.h"
int t64v_rom_round_sweep_m508(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
int t64v_rom_round_return_m508(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish);
/* One original selector7 or8 update, including next dispatch.
 * Stops at actual restart1 or final-result10 before their bodies. */
int t64v_rom_round_decision_m508(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out);
#endif
