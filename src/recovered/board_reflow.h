#ifndef T64V_BOARD_REFLOW_H
#define T64V_BOARD_REFLOW_H
#include "marked_rows.h"
#include <stdint.h>

/* Original Japanese Tetris 64 N64 0x800174B0..0x800177F0.
 * Performs ORIGINAL post-clear cell reflow for each row bottom-up,
 * including original per-column destination tracking, special 2x
 * cell handling and animation displacement bytes board+0x620.
 *
 * This raw C helper assumes an original internally consistent
 * encoded board: 0 <= width <= 20, 0 <= height <= 32;
 * special horizontally paired 0x10/0x30/0x40/0x80 types cannot
 * start at the last column, nor should vertical half-cells exist
 * outside the board. The future public-facing adapter MUST validate
 * this to avoid the original N64 out-of-range behavior.
 *
 * Caller carries board-relative big-endian original 0x900-byte RAM,
 * not any bundled ROM data. Does not advance the original game tick.
 */
void t64v_original_board_reflow(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
