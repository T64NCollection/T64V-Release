#ifndef T64V_BOARD_CREATE_DISPLAY_M475_H
#define T64V_BOARD_CREATE_DISPLAY_M475_H

#include "t64v_rom_reader.h"
#include "../src/recovered/board_create_slot_m472.h"

/* Byte zero maps to the original board display-list arena at 0x800DE100.
 * cursor holds the guest address stored at 0x800DE0F8. */
#define T64V_BOARD_DISPLAY_BASE UINT32_C(0x800DE100)
typedef struct {
    uint8_t *bytes;
    size_t capacity;
    uint32_t cursor;
} T64VBoardDisplayArenaM475;

/* Original active-board startup, PC 0x80012CF8 through the return to
 * 0x80012D64. The first active board resets the arena using the flag
 * in prefix->global_word. Subsequent boards append. Each writes five
 * guest display-list pointers, the original option/reset fields and
 * the first drop interval. The caller owns the whole mapped arena.
 *
 * Returns a T64V_ROM_* code. State, board and arena are published
 * together on success. ROM read statistics follow the reader's API. */
int t64v_rom_board_create_display_m475(
    T64VRom *rom, const T64VOriginalSetupStateM468 *setup,
    T64VBoardCreatePrefixM471 *prefix, T64VBoardCreateSlotM472 *slot,
    T64VBoardDisplayArenaM475 *arena);

#endif
