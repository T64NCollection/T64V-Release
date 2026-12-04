#ifndef T64V_SCORE_SWEEP_M502_H
#define T64V_SCORE_SWEEP_M502_H
#include "t64v_active_sweep_m496.h"
#include "t64v_board_start_events_m481.h"
/* Same normal selector3 sweep, with the live signed count from
 * 8013FD94 pointee+0E and fixed 80143440 records carried in M481.
 * No guest pointer dereference, no new copy of persistent records.
 * All board/scene/event/audio changes publish together. */
int t64v_rom_score_sweep_m502(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
/* Internal callback variant, also atomic on its caller's records. */
int t64v_rom_board_state_with_status_m502(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardSelector3M492 *current,T64VBoardStartAudioM481 *audio,
    T64VBoardStateM493 *out);
#endif
