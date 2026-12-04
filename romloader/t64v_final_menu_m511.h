#ifndef T64V_FINAL_MENU_M511_H
#define T64V_FINAL_MENU_M511_H
#include "t64v_round_confirm_m510.h"
typedef struct {
    T64VActiveSweepM496 sweep;
    uint32_t branch,stop_pc,filtered_event,next_pc;
} T64VFinalMenuM511;
int t64v_rom_final_menu_sweep_m511(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
int t64v_rom_final_menu_return_m511(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish);
/* Actual selector10 sweep and YES/NO input. For ongoing menu updates,
 * runs through next dispatch. On confirmation stops at common UPDATE
 * 15580 before a rematch or outer-scene transition. No invented return. */
int t64v_rom_final_menu_m511(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VFinalMenuM511 *out);
int t64v_rom_single_retry_sweep_m525(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
int t64v_rom_single_retry_return_m525(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *finish);
/* Complete selector10 update, including confirmed YES or NO dispatch.
 * Does not execute the next selector0/11 body. */
int t64v_rom_single_retry_m525(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VFinalMenuM511 *out);
#endif
