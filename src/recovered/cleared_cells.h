#ifndef T64V_CLEARED_CELLS_H
#define T64V_CLEARED_CELLS_H
#include "marked_rows.h"
#include <stdint.h>

/*
 * Original N64 0x80017330..0x800174AC: after line-clear countdown,
 * clear occupied cells from marked rows and repair special double
 * cell halves in adjacent vertical rows using original +0xA4
 * mask. This is NOT the final 0x800174B0 grid collapse/reflow.
 * Original board 20-byte grid stride and exact encoded flag
 * values 0x30/0xC0 are preserved.
 */
void t64v_original_clear_marked_cells(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]);
#endif
