#ifndef T64V_BOARD_CREATE_LOOP_M477_H
#define T64V_BOARD_CREATE_LOOP_M477_H

#include "t64v_board_create_display_m475.h"
#include "../src/recovered/board_create_layout_m474.h"

typedef struct {
    T64VBoardCreateSlotM472 slot;
    T64VBoardCreateLayoutM474 layout;
    T64VBoardDisplayArenaM475 arena;
} T64VBoardCreateLoopM477;

/* Original 12D78..12DB0. Generate the opening piece, promote it,
 * generate its replacement preview, then advance the active slot.
 * An error preserves all caller state apart from ROM read statistics. */
int t64v_rom_board_create_pieces_m477(
    T64VRom *rom, const T64VOriginalSetupStateM468 *setup,
    const T64VBoardCreateLayoutM474 *layout, T64VBoardCreateSlotM472 *slot);

/* Start after M471 with slot.index = slot.active_ordinal = 0 and
 * slot.stop_pc = 0x80012AE4. Board records, controller descriptors,
 * score data and the drawing buffer belong to the caller. A failed
 * stage leaves slot.stop_pc set to that stage for a retry. Reaching
 * 0x80012DB4 completes all four slots and repeated calls have no effect. */
int t64v_rom_board_create_loop_m477(
    T64VRom *rom, const T64VOriginalSetupStateM468 *setup,
    const T64VOriginalUpdateHandlerEntry *entry, T64VBoardCreatePrefixM471 *prefix,
    T64VBoardCreateLoopM477 *loop, const uint8_t *saved, size_t saved_bytes);

#endif
