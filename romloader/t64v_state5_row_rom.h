#ifndef T64V_STATE5_ROW_ROM_H
#define T64V_STATE5_ROW_ROM_H
#include "t64v_rom_reader.h"
#include "../src/recovered/marked_rows.h"
#include <stdint.h>

/*
 * Original raw state5 AFTER original 0x8001330C board-step(a1=0),
 * composing exact source countdown 0x800138E8, original
 * 0x80017B34 forward row repair and original 0x800179E8
 * RNG-driven replacement row contents, with 0x800459C4
 * player cell byte read from owner's fully verified ROM.
 *
 * This is not the game-worker board-step, global/scene state,
 * or original 0x80012F94 common epilogue. Caller must supply
 * those as separately source-recovered.
 *
 * NO owner ROM game data embedded, read-only SHA-verified
 * external file, including .z64/.v64/.n64.
 *
 * Errors leave original board and pending state unchanged.
 */
int t64v_rom_state5_after_step(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t *pending_source_state);
#endif
