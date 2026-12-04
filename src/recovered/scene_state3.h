#ifndef T64V_SCENE_STATE3_H
#define T64V_SCENE_STATE3_H
#include <stdint.h>

/*
 * Japanese Tetris 64 original N64 resident source
 * 0x8001F8E0..0x8001FA6C, INTERNAL raw scene index 3.
 *
 * Source N64 globals are mutable live game runtime state;
 * do NOT infer a public menu mode from the raw scene index.
 * External callbacks 0x8001D118, 0x8001D2C4,
 * 0x8000E554 remain caller-supplied.
 */
typedef struct {
    int16_t current;           /* N64 0x800DEA34 */
    int16_t desired;           /* N64 0x800DEA38 */
    int16_t transition;        /* N64 0x800DEA36 */
    int16_t saved;             /* N64 0x800DEA3A */
    int16_t wait_counter;      /* N64 0x800DEA28 */
    int16_t phase_counter;     /* N64 0x800DEA2C */
    int16_t phase_period;      /* N64 0x800DEA2E */
    uint8_t phase_flag;        /* N64 0x800DEB68 */
    uint32_t output_pending;   /* N64 0x800DD550 */
    uint32_t auxiliary_busy;   /* N64 0x80042EE8 */
    uint32_t global_event;     /* N64 0x800DEB98 */
    uint32_t dispatch_token;   /* N64 0x800C82A4, cleared by outer dispatcher */
} T64VOriginalSceneState3;

enum T64VOriginalScene3Call {
    T64V_SCENE3_INPUT=1,       /* N64 JAL 0x8001D118 */
    T64V_SCENE3_NEGATIVE_WAIT=2, /* N64 JAL 0x8001D2C4 */
    T64V_SCENE3_TRANSITION=3   /* N64 JAL 0x8000E554(a0=15) */
};
typedef void (*T64VOriginalScene3Invoke)(
    void *opaque,int source_callback,T64VOriginalSceneState3 *state);

/*
 * Called after original scene dispatcher has already
 * zeroed independent global0x800C82A4.
 * source_input_flags is the ACTUAL source a3 aggregator
 * output, NOT a guessed controller mapping.
 *
 * Returns number of original external calls (0..2)
 * or -1 for NULL arguments. On valid source state,
 * original signed halfword SH16 wrap/branch delays
 * and event/phase writes are reconstructed exactly.
 */
int t64v_original_scene_state3(
    T64VOriginalSceneState3 *state,uint32_t source_input_flags,
    T64VOriginalScene3Invoke callback,void *opaque);
#endif
