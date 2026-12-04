#ifndef T64V_ROW_GENERATOR_ROM_H
#define T64V_ROW_GENERATOR_ROM_H
#include "t64v_rom_reader.h"
#include "../src/recovered/marked_rows.h"
#include <stdint.h>

/*
 * Read original N64 LBU 0x800459C4 + signed board+0x312
 * from the fully SHA256-verified owner ROM, then invoke
 * source-recovered 0x800179E8 original row generator.
 *
 * Original player index valid 0..3; higher signed indices
 * would read unrelated owner-ROM bytes, so refuse safely.
 * No hardcoded Nintendo bytes or extracted game tables.
 * All parameter/ROM read errors leave original board intact.
 */
int t64v_rom_generate_board_row(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t row);
#endif
