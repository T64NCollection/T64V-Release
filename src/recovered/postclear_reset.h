#ifndef T64V_POSTCLEAR_RESET_H
#define T64V_POSTCLEAR_RESET_H
#include "marked_rows.h"
#include <stdint.h>

/* Original Japanese Tetris 64 MIPS 0x800169DC..0x80016A00.
 * After 0x800174B0 reflow, reset EXACTLY 34 bytes starting
 * at original board+0x8C8, without clearing any adjacent grid
 * state/masks. Original C raw helper expects original board RAM.
 */
void t64v_original_reset_marked_rows(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
