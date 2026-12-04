#ifndef T64V_SESSION_RAW_M551_H
#define T64V_SESSION_RAW_M551_H
#include "t64v_session_input_m549.h"
#include "../../romloader/t64v_match_transition_m512.h"
/* Advance one initialized session UPDATE, then run exactly one original
 * controller poll at its next-dispatch boundary. Caller decides cadence.
 * On failure input clock, session state and report remain unchanged
 * (ROM reader cache/IO telemetry may advance). No device polling. */
int t64v_session_raw_tick_m551(T64VRom *rom,
    const T64VRawPad raw[4],T64VSessionInputClockM549 *clock,
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out);
/* Same atomic original poll, with optional live mode-selector gates. */
int t64v_session_raw_tick_m565(T64VRom *,const T64VRawPad [4],
    T64VSessionInputClockM549 *,const T64VSingleSessionM546 *,
    const T64VMainModeGatesM565 *,T64VSingleTickM546 *);
#endif
