#ifndef T64V_ROTATION_STEP_H
#define T64V_ROTATION_STEP_H
#include <stdint.h>

/*
 * Original N64 Tetris 64 0x80016540..0x800166C8 full rotation
 * decision state machine. Input decoder 0x800162EC has been
 * separately verified; original kick-search callbacks either
 * 0x80016328 or 0x80016434 are verified separately.
 *
 * This routine applies EXACTLY ONE original game-worker invocation,
 * NOT one rendered Vita 60Hz frame.
 */
typedef struct {
    int16_t active;            /* board+0x324 */
    uint16_t rotation_bits;    /* board+0x322 */
    uint8_t reverse_rotation;  /* board+0x2CB */
    uint8_t retry_enabled;     /* board+0x2C8 */
    int16_t logical_selector;  /* board+0x350 */
    int16_t display_selector;  /* board+0x352 */
    int16_t pending_offset;    /* board+0x354 */
    int16_t piece_x;           /* board+0x358 */
    int16_t piece_y;           /* board+0x35A */
    int16_t phase_1;           /* board+0x362 */
    int16_t phase_2;           /* board+0x364 */
    uint32_t global_event_bits; /* N64 runtime 0x800DEB98 */
} T64VRotationStepState;

typedef int32_t (*T64VRotationTry)(void *opaque,
                                   const T64VRotationStepState *state,
                                   int32_t selector, int use_boundary_only,
                                   int32_t *horizontal_kick);
typedef void (*T64VRotationAdjustY)(void *opaque,
                                    T64VRotationStepState *state,
                                    int32_t original_a1);

void t64v_rotation_update(T64VRotationStepState *state,
                          int use_boundary_only,
                          T64VRotationTry try_rotation,
                          T64VRotationAdjustY adjust_y,
                          void *context);
#endif
