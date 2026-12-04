#ifndef T64V_VITA_SESSION_POLL_TV_M728_H
#define T64V_VITA_SESSION_POLL_TV_M728_H
#include "t64v_vita_session_pads_m553.h"
/* Explicit opt-in for a caller that has selected Vita TV external input.
 * Documented physical ports 1..4 map to stable N64 slots 0..3.
 * Only DS3/DS4 types are sampled; virtual/local/unknown types are absent.
 * The caller owns mode selection. This does not replace port0 local polling,
 * discover the hardware model, join players, or change controller ownership.
 * Return 0 after mapping a complete sample. Missing ports and a per-port
 * SCE_CTRL_ERROR_NO_DEVICE become neutral error=1 samples. Other SDK errors
 * are returned unchanged; unexpected nonnegative results return -1.
 * Any failure leaves out unchanged. No extra scene tick or global state. */
int t64v_vita_session_poll_tv_m728(T64VRawPad out[4]);
#ifdef T64V_ATTACK_CONTROLS_M963
/* Sample even when eligible is zero to track releases across scope changes.
 * A failed sample leaves both the controls and output state unchanged. */
int t64v_vita_session_poll_tv_attack_m963(T64VVitaAttackControlsM963 *controls,
    unsigned eligible,T64VRawPad out[4]);
#endif
#endif
