#ifndef T64V_BOARD_STATE5_ROW_BRIDGE_H
#define T64V_BOARD_STATE5_ROW_BRIDGE_H
#include "board_state5_row_repair.h"
#include <stdint.h>

/*
 * Source-equivalent original raw board state5 AFTER 0x1330C
 * board-step(a1=0). Original 0x138E8..0x13920 optionally
 * invokes ORIGINAL 0x17B34(board,1) row repair, then reloads
 * and decrements source original board+0x2F4 countdown.
 *
 * The source row generator 0x800179E8 is still an EXTERNAL
 * dependency and MUST be supplied when original counter
 * is nonzero. Native rejects missing generator/unsafe
 * original geometry before mutating board.
 * Return original pending state or INT16_MIN on error.
 */
int16_t t64v_original_state5_with_row_repair(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    T64VOriginalRowGenerator generator,void *opaque);
#endif
