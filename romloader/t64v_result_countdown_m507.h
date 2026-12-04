#ifndef T64V_RESULT_COUNTDOWN_M507_H
#define T64V_RESULT_COUNTDOWN_M507_H
#include "t64v_multi_winner_m506.h"
typedef struct {
    T64VActiveSweepM496 sweep;
    uint32_t filtered_event,next_pc;
} T64VResultCountdownM507;
int t64v_rom_result_sweep_m507(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
int t64v_rom_result_return_m507(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish);
/* One real selector4 update, through the next dispatch. Expiry reaches
 * selector7, without executing its body. Atomic on all live records. */
int t64v_rom_result_countdown_m507(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out);
int t64v_rom_single_countdown_sweep_m521(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
int t64v_rom_single_countdown_return_m521(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish);
/* Full single-player selector4 update, through saved5/9/10 dispatch.
 * Destination selector body is not executed. */
int t64v_rom_single_countdown_m521(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out);
/* Original selector5 holds the B-Type objective result for 240 updates.
 * Expiry writes the selected board's level/height and queues selector1. */
int t64v_rom_objective_sweep_m522(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
int t64v_rom_objective_return_m522(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish);
int t64v_rom_single_objective_m522(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out);
/* M523 name editor at 8001489C, editing only. A pending record
 * insertion is refused atomically by the complete-frame API. */
int t64v_rom_highscore_name_m523(T64VRom *rom,uint8_t scene[360],
    uint8_t board[2304],const uint8_t pads[64],uint32_t *event);
int t64v_rom_highscore_sweep_m523(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out);
int t64v_rom_highscore_return_m523(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep,T64VBoardCreateFinishM479 *finish);
int t64v_rom_highscore_frame_m523(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VResultCountdownM507 *out);
/* Original RAM images, including the 4-byte final encoder word at
 * DF8A4. No filesystem or EEPROM I/O is performed. */
typedef struct {
    uint8_t working[388],encoded[392];
    uint32_t next_block,operation_flag;
} T64VHighscoreSaveM524;
int t64v_rom_highscore_commit_m524(T64VRom *rom,uint8_t scene[360],
    uint8_t board[2304],T64VHighscoreSaveM524 *save);
int t64v_rom_highscore_sweep_m524(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardCreateLayoutM474 *layout,const T64VBoardNextWorkerM485 *worker,
    T64VBoardStartAudioM481 *audio,T64VActiveSweepM496 *out,T64VHighscoreSaveM524 *save);
int t64v_rom_highscore_frame_m524(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VHighscoreSaveM524 *save,
    T64VResultCountdownM507 *out);
#endif
