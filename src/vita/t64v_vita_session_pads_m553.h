#ifndef T64V_VITA_SESSION_PADS_M553_H
#define T64V_VITA_SESSION_PADS_M553_H
#include <psp2/ctrl.h>
#include "../recovered/controller_state.h"
/* Gameplay mappings shared by handheld and Vita TV:
 * D-pad directions -> N64 D-pad; Circle=A, Cross or Square=B, Start=Start.
 * Select/Share, PS, L/R, Triangle stay platform controls.
 * No automatic mapping of physical ports or controller hotplug.
 * No Bio Sensor fabrication, analog or C-button emulation.
 * An absent sample must be all-zero buttons. */
int t64v_vita_session_map_m553(const SceCtrlData pads[4],
    const uint8_t valid[4],T64VRawPad out[4]);
/* Only documented local port0 sampling. User-supplied logical
 * physical slot (0..3), other slots marked absent. No scene tick. */
int t64v_vita_session_poll_local_m553(unsigned slot,T64VRawPad out[4]);
#ifdef T64V_ATTACK_CONTROLS_M963
typedef struct {
    uint8_t blocked[4];
} T64VVitaAttackControlsM963;

/* Private TV mapping for eligible living boards. Triangle cycles and R/R1
 * sends. A command held through a chord, ineligible tick, or reconnect
 * requires a physical release. Keep one zero-initialized state per TV loop. */
int t64v_vita_session_map_attack_m963(T64VVitaAttackControlsM963 *controls,
    const SceCtrlData pads[4],const uint8_t valid[4],unsigned eligible,T64VRawPad out[4]);
#endif
#endif
