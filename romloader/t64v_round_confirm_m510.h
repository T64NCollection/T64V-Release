#ifndef T64V_ROUND_CONFIRM_M510_H
#define T64V_ROUND_CONFIRM_M510_H
#include "t64v_round_restart_m509.h"
#include "t64v_audio_resource_m490.h"
typedef struct {
    T64VBoardStartResourceM483 resource;
    T64VAudioQueueM489 queue;
    T64VAudioResourceM490 loader;
} T64VRoundAudioM510;
typedef struct {
    T64VBoardConfirmM487 confirm;
    T64VAudioQueueReportM489 queue;
    T64VAudioResourceReportM490 loader;
    uint32_t filtered_event,next_pc;
} T64VRoundConfirmM510;
/* Caller supplies live queue message padding; the original two initialized
 * halfwords are written here. A negative music code skips the loader and
 * leaves its report zeroed. Nonnegative codes use the disabled loader. */
int t64v_rom_round_confirm_m510(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VRoundAudioM510 *audio,
    T64VRoundConfirmM510 *out);
/* Step the multiplayer start prompt with the input already decoded for
 * this update. Only participating controllers can confirm. An ordinary
 * wait accepts NULL audio, leaves supplied audio untouched, and reports
 * only filtered_event and next_pc. Confirmation consumes the live
 * audio queue and returns the full M510 report. pads is the next sample. */
int t64v_rom_round_start_m517(T64VRom *rom, const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64], T64VMultiFrameM505 *frame, T64VRoundAudioM510 *audio,
    T64VRoundConfirmM510 *out);
#endif
