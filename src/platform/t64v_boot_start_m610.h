#ifndef T64V_BOOT_START_M610_H
#define T64V_BOOT_START_M610_H
#include "t64v_boot_game_m609.h"
#include "../../romloader/t64v_round_confirm_m510.h"
/* Advance the original start prompt with a transaction-local raw poll.
 * Audio queue backing is explicitly caller owned; no playback implied. */
int t64v_boot_start_m610(T64VRom *,const T64VBoardCreateLayoutM474 *,
    T64VMultiFrameM505 *,T64VRoundAudioM510 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],T64VRoundConfirmM510 *);
#endif
