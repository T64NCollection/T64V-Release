#ifndef T64V_GRAVITY_TICK_H
#define T64V_GRAVITY_TICK_H
#include <stdint.h>

/*
 * State subset accessed by original Tetris 64 gravity/countdown function
 * N64 0x80016800..0x800168BC.
 * Field names are provisional pending entire game-state reconstruction.
 */
typedef struct {
    int16_t active;               /* board+0x324 */
    uint16_t buttons_or_flags;    /* board+0x320; bit 0x0400 matters */
    int16_t step_remaining;       /* board+0x35E */
    int16_t step_interval;        /* board+0x326 */
    int16_t piece_y;              /* board+0x35A */
    int16_t shape_selector;          /* board+0x350: ROM shape orientation */
    int16_t lock_remaining;       /* board+0x360 */
    int16_t lock_state;           /* board+0x31A */
} T64VGravityState;

/* This callback represents the original placement/collision function
 * 0x80015CE0 called with board*, a1=board+0x350, a2=0,a3=1.
 * The input has already passed validation by the caller. Returns
 * nonzero if the original game accepts moving down by one cell.
 * a1 is the original ROM shape selector, NOT board x-coordinate.
 * It is supplied externally until the original collision routine
 * is independently recovered and tested.
 */
typedef int32_t (*T64VCanMoveDown)(void *context, int16_t shape_selector,
                                   int32_t horizontal, int32_t vertical);

/*
 * Native original countdown/state logic, one ORIGINAL game-worker
 * invocation. This function DOES NOT decide when to invoke the tick.
 * Original N64 sim cadence (30/60/other) remains unknown.
 * Returns void as original v0 return is not meaningful.
 */
void t64v_gravity_update(T64VGravityState *state, T64VCanMoveDown can_move,
                         void *context);
#endif
