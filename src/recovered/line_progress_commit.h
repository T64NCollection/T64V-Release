#ifndef T64V_LINE_PROGRESS_COMMIT_H
#define T64V_LINE_PROGRESS_COMMIT_H
#include "marked_rows.h"
#include <stdint.h>

/* Original Japanese Tetris 64 N64 caller instructions
 * 0x80013658..0x80013688: after original 0x80017330 cell
 * cleanup but before final 0x800174B0 board reflow.
 *
 * Original source computes adjustment = signed(+0x33C)
 * + signed(+0x346) - 2, saves it to caller stack+0x34;
 * when adjustment>0 increments original signed 16-bit
 * board+0x300 (wrapping to 16 bit).
 * Calls actual original 0x80017C88 mode-progress helper,
 * passing signed board+0x338 accumulator and storing
 * low 16 bits of result into board+0x32E.
 *
 * This native helper returns original caller adjustment, NOT
 * an original function return value. Remaining mode-specific
 * scoreboard/global events and real game tick remain unported.
 */
int32_t t64v_original_commit_line_progress(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
