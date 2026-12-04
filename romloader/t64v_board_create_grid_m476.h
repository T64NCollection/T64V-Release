#ifndef T64V_BOARD_CREATE_GRID_M476_H
#define T64V_BOARD_CREATE_GRID_M476_H

#include "t64v_rom_reader.h"
#include "../src/recovered/board_create_slot_m472.h"

/* Continue one active board at 0x80012D64. Initializes the N64 row
 * metadata, cells and marked rows, optionally fills starting rows,
 * and sets the preview defaults before the first piece is selected.
 * Stop at the original JAL 0x80012D78. Errors preserve the slot. */
int t64v_rom_board_create_grid_m476(T64VRom *rom, T64VBoardCreateSlotM472 *slot);

#endif
