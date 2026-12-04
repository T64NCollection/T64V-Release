#ifndef T64V_BOARD_PRE_DISPATCH_H
#define T64V_BOARD_PRE_DISPATCH_H

#include "marked_rows.h"
#include <stdint.h>

/*
 * Original Japanese Tetris 64 resident N64 MIPS source
 * 0x80013394..0x80013488, immediately BEFORE the original
 * nine-state board jump table 0x8001348C..0x800134A8.
 *
 * This includes the independently verified source state latch
 * 0x80013394..0x800133AC plus original signed budget
 * reconciliation, conditional global event bit0x40 and
 * original global mode-bit filtering.
 *
 * Returns current signed board+0x318 after latch. Actual ROM
 * jump target is resolved separately by t64v_rom_board_state_target
 * from fully verified owner-ROM table. This models original
 * source statements, not the entire 0x80013388 game-worker
 * C function and not the actual original N64 worker clock.
 */
int16_t t64v_original_board_pre_dispatch(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_mode,uint32_t *global_event_word);
#endif
