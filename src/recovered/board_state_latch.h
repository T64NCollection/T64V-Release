#ifndef T64V_BOARD_STATE_LATCH_H
#define T64V_BOARD_STATE_LATCH_H
#include "marked_rows.h"
#include <stdint.h>

/* Original N64 Tetris64 main board worker 0x80013398..0x800133AC.
 * Copies ORIGINAL prior +0x318 -> historical +0x316, and
 * pending next +0x31A -> active +0x318 (signed MIPS LH/SH).
 * This is ONLY the original state-register latch, not
 * remaining 0x133B0..0x13488 pre-dispatch flag logic.
 */
void t64v_original_board_state_latch(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
