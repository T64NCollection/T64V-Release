#ifndef T64V_BOARD_ROW_GENERATOR_H
#define T64V_BOARD_ROW_GENERATOR_H
#include "marked_rows.h"
#include <stdint.h>

/*
 * Full original Japanese N64 Tetris64 original source
 * 0x800179E8..0x80017B30, external source generator invoked
 * from 0x80017B34 with board* and row index.
 *
 * The original LBU byte at N64 0x800459C4+board[+0x312]
 * must be read from the user's FULL SHA-256 verified ROM
 * by the caller, never embedded as Nintendo game data.
 *
 * Exactly 2 + (3..7) original board RNG-B calls, original
 * random selection WITHOUT replacement, and source row
 * writes at board+0x378 + row*20 + column.
 *
 * Native safety: 7<=width<=20, 1<=height<=32,
 * 0<=row<height; player index is validated in ROM wrapper.
 * Returns 0 or -1 on unsafe geometry with NO mutations.
 * Original game does not guard pathological width<7, where
 * the generated 3..7 candidates may exceed the stack array.
 */
#define T64V_ROW_GENERATOR_MAX_HEIGHT 32
int t64v_original_generate_board_row(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t original_row,uint8_t original_rom_cell_byte);
#endif
