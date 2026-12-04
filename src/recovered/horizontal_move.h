#ifndef T64V_HORIZONTAL_MOVE_H
#define T64V_HORIZONTAL_MOVE_H
#include <stdint.h>

/*
 * Original Japanese Tetris 64 resident MIPS 0x800166CC..0x800167FC.
 * The original board fields are signed halfwords, except input bits.
 *
 * 0x0200: negative x (left), 0x0100: positive x (right).
 * If both are set, original MIPS prioritizes 0x0200.
 *
 * After the first accepted collision check, original code updates x,
 * then invokes collision again with the same x step: a failed second
 * check sets original global rendering/event bits 0x800DEB98 |= 2.
 *
 * This routine updates game state ONCE per original game-worker call,
 * not once per Vita 60Hz rendered frame. Game logic Hz is unproven.
 */
typedef struct {
    int16_t active;           /* board+0x324 */
    uint16_t input_bits;      /* board+0x320 */
    int16_t selector;         /* board+0x350 */
    int16_t piece_x;          /* board+0x358 */
    int16_t last_direction;   /* board+0x356 */
    int16_t repeat_countdown; /* board+0x35C */
    int16_t rotation_wait_1;  /* board+0x362 */
    int16_t rotation_wait_2;  /* board+0x364 */
    uint32_t global_event_bits; /* original RAM 0x800DEB98 */
} T64VHorizontalMoveState;

/*
 * Original collision 0x80015CE0 invoked with
 * (board, selector, last_direction, 0).
 * Native callback reads current piece_x from state (a0=board).
 * This gives the same interface used for recovered gravity and
 * shape collision, and is exercised by exact MIPS stub parity tests.
 */
typedef int32_t (*T64VHorizontalCollision)(
    void *context, const T64VHorizontalMoveState *state,
    int16_t selector,int32_t offset_x,int32_t offset_y);

void t64v_horizontal_move(T64VHorizontalMoveState *state,
                          T64VHorizontalCollision can_place,
                          void *context);
#endif
