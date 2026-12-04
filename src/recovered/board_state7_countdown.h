#ifndef T64V_BOARD_STATE7_COUNTDOWN_H
#define T64V_BOARD_STATE7_COUNTDOWN_H
#include "marked_rows.h"
#include <stdint.h>

/*
 * Original owner Nintendo64 Tetris64 source 0x800139CC..0x80013A0C
 * AFTER original board-step 0x8001330C(a1=0) invocation.
 *
 * This is raw original per-board state7, NOT the developer
 * prototype's phase enum or an identified UI game mode.
 * Original signed 16-bit halfwords wrap on MIPS SH, including
 * signed timer comparisons AFTER source decrement.
 * Returns resulting original pending state +0x31A.
 */
int16_t t64v_original_board_state7_after_step(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
