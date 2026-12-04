#ifndef T64V_SCENE_STATES_0_2_H
#define T64V_SCENE_STATES_0_2_H
#include <stdint.h>
/*
 * Original N64 owner ROM scene dispatcher entry points:
 * state0 0x8001F72C..0x8001F78C
 * state1 0x8001F790..0x8001F834
 * state2 0x8001F838..0x8001F8DC.
 * These are INTERNAL original scene states, NOT public
 * user-selectable game modes.
 *
 * Global source N64 RAM words/halfwords:
 * 0x800DEA34 state current, 0x800DEA38 desired,
 * 0x800DEA36 previous/transition, 0x800DEA3A saved,
 * 0x800DEA28 signed busy wait counter,
 * 0x800DD550 pending output message,
 * 0x80042EE8 busy graphics/aux task.
 * original_inputs_flags is original scene aggregator's
 * output a3 (OR of eight source LHU input fields).
 */
typedef struct {
    int16_t scene_current;
    int16_t scene_desired;
    int16_t scene_transition;
    int16_t scene_saved;
    int16_t wait_counter;
    uint32_t output_pending;
    uint32_t auxiliary_busy;
    uint32_t dispatch_token; /* N64 0x800C82A4 cleared by dispatcher */
} T64VOriginalSceneState012;

enum T64VOriginalScene012Call {
    T64V_SCENE_0_ACTIVE=1,  /* original 0x8001D08C */
    T64V_SCENE_1_START=2,   /* original 0x8001D0B0 */
    T64V_SCENE_2_START=3,   /* original 0x8001D0D4 */
    T64V_SCENE_TRANSITION=4 /* original 0x8000E554(a0=15) */
};
typedef void (*T64VOriginalScene012Invoke)(
    void *opaque,int original_callback,T64VOriginalSceneState012 *state);

/* Return external callback count (0 or 1) or -1 for unsupported
 * source scene/null pointers. Callback side effects are EXTERNAL,
 * this reconstructs original branching and signed SH16 writes.
 */
int t64v_original_scene_state_0_2(
    int source_scene_index,
    T64VOriginalSceneState012 *state,
    uint32_t original_inputs_flags,
    T64VOriginalScene012Invoke callback,void *opaque);
#endif
