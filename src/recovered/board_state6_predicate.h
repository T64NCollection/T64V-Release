#ifndef T64V_BOARD_STATE6_PREDICATE_H
#define T64V_BOARD_STATE6_PREDICATE_H
#include "marked_rows.h"
#include <stdint.h>

/*
 * Exact original N64 ROM source 0x80017884..0x800178D8:
 * if signed global state at 0x800DEA3C != 3 =>0;
 * if signed board+0x374 width <=0 =>0;
 * else returns one iff any original source byte at
 * board+0x42C through +0x42C+width-1 is nonzero.
 *
 * Original ROM does NOT bounds-check the width.
 * Native rejects out-of-bounds synthetic width by
 * returning -1, which is NOT original boolean result.
 * Caller must handle -1 and never treat it as success.
 */
int32_t t64v_original_state6_predicate(
    const uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_state);
#endif
