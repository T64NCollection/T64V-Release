#ifndef T64V_BOARD_STATE8_GRID_ADVANCE_H
#define T64V_BOARD_STATE8_GRID_ADVANCE_H
#include "marked_rows.h"
#include <stdint.h>

/*
 * Full original Tetris 64 N64 source 0x800178DC..0x800179E4
 * called by raw original board state8 at 0x80013A10.
 *
 * The function walks original board+0x328 signed cursor, the
 * original 20-byte-stride board+0x378 cell grid, and original
 * per-row big-endian 32-bit masks at board+0x12C/+0x130.
 * Uses original MIPS SLLV low-5-bit shift masking and SH16
 * signed countdown wrap. It is NOT the original game's entire
 * state8 or common 0x80012F94 board epilogue.
 *
 * Returns 0 on a fully completed source-equivalent callback,
 * -1 on unsafe native geometry (N64 original lacks bounds
 * checks and can divide by 0). On error makes NO changes.
 * Signed negative original cursor returns success unchanged,
 * even if other board geometry is invalid (source BLTZ).
 *
 * Safe native geometry: 1<=width<=20, 0<=height<=32;
 * cursor>=0. Requires 0x900 original-format board bytes.
 */
int t64v_original_state8_grid_advance(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
