#ifndef T64V_LINE_BLINK_H
#define T64V_LINE_BLINK_H
#include <stdint.h>
#include "marked_rows.h"

/* Original N64 Tetris 64 VRAM 0x800170B8..0x8001732C:
 * per-worker line-clear animation bitmask toggle.
 * Operates board-relative original big-endian RAM image.
 * Original countdown at board+0x340 is set to 30 by original
 * marked-row metadata consumer, and decremented by a separate
 * N64 board update function.
 *
 * This routine touches per-row mask words at +0x1b0/+0x1b4/
 * +0x1b8, NOT original occupied grid bytes at +0x378.
 */
void t64v_original_line_blink(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
