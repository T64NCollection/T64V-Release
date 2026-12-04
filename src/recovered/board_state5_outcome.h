#ifndef T64V_BOARD_STATE5_OUTCOME_H
#define T64V_BOARD_STATE5_OUTCOME_H
#include "marked_rows.h"
#include <stdint.h>

/* Original N64 resident 0x800138E8..0x80013920 AFTER
 * original 0x8001330C board-step(a1=0).
 * Source calls external 0x80017B34(a1=1) ONLY when the
 * original signed board+0x2F4 was nonzero. Its effects
 * are explicit: caller must supply original behavior.
 * This is a source state segment, not a complete game.
 * Native returns INT16_MIN (no mutation) when original
 * +0x2F4 nonzero but required original callback is NULL;
 * normal source result is pending original state (5 or6).
 */
typedef void (*T64VOriginalState5Effect)(
    void *opaque,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t original_arg);
int16_t t64v_original_state5_after_step(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    T64VOriginalState5Effect effect,void *opaque);
#endif
