#ifndef T64V_BOARD_STATE6_RESULT_H
#define T64V_BOARD_STATE6_RESULT_H
#include "marked_rows.h"
#include <stdint.h>

/* Original source 0x80013930..0x800139BC AFTER
 * original 0x8001330C board-step(a1=0) and original
 * 0x80017884 predicate. Parameter 'predicate_result'
 * is the actual callback return, not a guessed mode.
 *
 * The original global halfword 0x800DEA62 is modeled
 * explicitly as caller-owned original per-player mask,
 * to avoid unbounded original RAM writes. Original player
 * shift masks source board+0x312 with 0x1F as MIPS SLLV.
 * Both pointers required; NULL returns INT16_MIN without
 * native state mutation (safe API boundary).
 */
int16_t t64v_original_state6_after_predicate(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t predicate_result,uint16_t *original_global_player_mask);

/* AFTER original 0x8001330C board-step(a1=0):
 * source-composed exact original 0x80017884 predicate
 * then 0x80013938..0x139BC state6 transitions.
 * Returns original pending state 7/8, or INT16_MIN
 * when original synthetic board geometry would exceed
 * native RAM bounds (original ROM does NOT protect this).
 * Requires valid nonnull board/mask.
 */
int16_t t64v_original_state6_with_scan(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_predicate_global_state,
    uint16_t *original_global_player_mask);
#endif
