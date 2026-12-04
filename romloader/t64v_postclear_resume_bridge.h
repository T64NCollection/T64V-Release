#ifndef T64V_POSTCLEAR_RESUME_BRIDGE_H
#define T64V_POSTCLEAR_RESUME_BRIDGE_H
#include "t64v_rom_reader.h"
#include "../src/recovered/marked_rows.h"
#include <stdint.h>

/*
 * Original source segment N64 0x80013730..0x80013788.
 *
 * After original 0x800177F4 animation tick:
 * - active !=0 => skip finish state change
 * - active ==0 => state 4, optionally rescan marked rows when
 *   original board+0x344 !=0 through original 0x80017074,
 *   if rows found transition to 2 and reset +0x340 timer to20
 * - completed flag !=0 => OR 4 into global event 0x800DEB98.
 *
 * Scanner executes original 0x80016C8C native source equivalent
 * and original 0x80016D00 ROM-backed metadata. Owner ROM MUST be
 * fully verified. This is a source segment, not original entire
 * board-update worker or complete gameplay state transition.
 *
 * Returns T64V_ROM_OK or validation/read error; no arbitrary
 * original N64 pointer writes. No ROM data embedded here.
 */
int t64v_postclear_resume_from_rom(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *event_word,int32_t animation_active,
    uint32_t animation_completed);
#endif
