#ifndef T64V_POSTCLEAR_ANIMATION_H
#define T64V_POSTCLEAR_ANIMATION_H
#include <stdint.h>
#include "marked_rows.h"

/*
 * Original Japanese N64 0x800177F4..0x80017880 post-reflow
 * animation displacement countdown at board+0x620 (stride20).
 * On each original game-worker invocation, subtract 8 (mod256)
 * from every nonzero animation byte. Return 1 if any were
 * nonzero on entry; set *completed_out=1 if any reached exactly
 * zero during this invocation; otherwise set it to zero.
 * This is original MIPS behavior, NOT Vita frame timing.
 *
 * Caller must validate 0<=width<=20 and 0<=height<=32.
 */
int32_t t64v_original_postclear_animation(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *completed_out);
#endif
