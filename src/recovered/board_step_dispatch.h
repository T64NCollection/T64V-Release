#ifndef T64V_BOARD_STEP_DISPATCH_H
#define T64V_BOARD_STEP_DISPATCH_H

#include "marked_rows.h"
#include <stdint.h>

/*
 * Source-exact Japanese Tetris 64 N64 0x8001330C..0x80013384.
 *
 * Existing recovered original callback source functions:
 * 0x80016540 rotation, 0x800166CC lateral,
 * 0x80016800 gravity, 0x800168C0 offset smoothing,
 * 0x80017C08 ROM-backed drop interval.
 *
 * Original a1 == 0 uses rotation(a1=1), lateral, smoothing,
 * interval recomputation, then signed board+0x35E =
 * signed board+0x326. ANY nonzero a1 takes rotation(a1=0),
 * lateral, gravity and smoothing, with no timer reset.
 *
 * Callback hooks make original side effects explicit; callers
 * must supply source-verified original implementations, not
 * substitute invented N64 game-worker rules. 0 means callback
 * success; nonzero aborts native invocation without rollback.
 */
enum T64VBoardStepHelper {
    T64V_STEP_ROTATION=1,
    T64V_STEP_LATERAL=2,
    T64V_STEP_GRAVITY=3,
    T64V_STEP_SMOOTH=4,
    T64V_STEP_INTERVAL=5
};
typedef int (*T64VBoardStepInvoke)(
    void *opaque,int helper,int32_t original_arg,
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);

/* Returns number of source helpers called (4), or first
 * negative callback error; original source calls exactly
 * 4 helpers for either a1 branch. Call order matters.
 */
int t64v_original_board_step_dispatch(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t original_a1,T64VBoardStepInvoke invoke,void *opaque);
#endif
