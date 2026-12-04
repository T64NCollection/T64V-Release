#ifndef T64V_BOARD_STATE5_ROW_REPAIR_H
#define T64V_BOARD_STATE5_ROW_REPAIR_H
#include "marked_rows.h"
#include <stdint.h>

/*
 * Source-equivalent original Japanese N64 0x80017B34..0x80017C04.
 * Copies (height - shift) source rows upward by shift with the
 * exact original 0x80027D10 forward byte-copy order, copying
 * 2*board+0x374 bytes per row at original grid +0x378
 * with fixed 20-byte row stride.
 *
 * Fills the trailing vacated rows by calling the still-separate
 * original 0x800179E8 generator (board, row). Caller MUST supply
 * original generator behavior when shift>0. The native operation
 * refuses missing required generator before any state mutation.
 *
 * Bounds for original 0x900-byte board memory and real initialized
 * board layout: width 1..20, height 0..32, 0<=shift<=height.
 * The final source row may read past its 20-byte stride for width>10,
 * but the maximum source byte remains inside the full 0x900 board.
 * Native returns -1 before mutation on invalid geometry/callback.
 * On valid input returns number of generated trailing rows.
 */
typedef void (*T64VOriginalRowGenerator)(
    void *opaque,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],int32_t row);
int t64v_original_state5_row_repair(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],int32_t original_shift,
    T64VOriginalRowGenerator generator,void *opaque);
#endif
