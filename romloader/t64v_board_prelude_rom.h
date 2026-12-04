#ifndef T64V_BOARD_PRELUDE_ROM_H
#define T64V_BOARD_PRELUDE_ROM_H
#include "t64v_rom_reader.h"
#include "../src/recovered/marked_rows.h"
#include <stdint.h>

/*
 * Native source-verified original board worker prelude:
 * original N64 0x80013394..0x800134A8.
 *
 * After original state latch, signed counter reconciliation
 * and mode-bit masks, select original code entrypoint from
 * the FULL SHA256-verified owner ROM's nine-way table.
 * Invalid signed current states take the actual original
 * N64 worker epilogue at 0x80013A18 instead of jumping.
 *
 * Returns T64V_ROM_OK, or a ROM reader/parameter error.
 * On success target_vram is an ORIGINAL N64 CODE POINTER,
 * not gameplay data, and no original ROM bytes are embedded.
 * Does not execute selected state handler or advance physics.
 */
int t64v_rom_board_pre_dispatch(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_mode,uint32_t *global_event_word,
    uint32_t *target_vram);
#endif
