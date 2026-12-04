#ifndef T64V_BOARD_WORKER_EPILOGUE_H
#define T64V_BOARD_WORKER_EPILOGUE_H
#include "marked_rows.h"
#include <stdint.h>

/*
 * Full original Japanese N64 Tetris64 ROM MIPS
 * 0x80012F94..0x800132B0 common board-worker epilogue
 * called after the 9-way original per-board state switch
 * at original 0x80013A18.
 *
 * Original external ROM LH at 0x80045A20+2*board+0x2F6
 * is original_mode_threshold, from an externally verified
 * owner-supplied ROM. Original runtime mutable Bio-record
 * at N64 0x8004E470+44*board+0x312 uses +0x27 validity
 * and signed +0x24 value and is CALLER-SUPPLIED, not a
 * baked-in value or Nintendo game asset.
 *
 * *global_event is source original N64 0x800DEB98.
 * Source original 0x80017C88 mode progression (already
 * independently source parity verified) is called inside.
 *
 * Does NOT execute the preceding per-state gameplay
 * handler, original global scene setup, or clock cadence.
 *
 * Requires nonnull original 0x900-byte board and event.
 * On valid initialized board and external supplied state,
 * reproduces source signed halfwords, 32-bit arithmetic,
 * MIPS branch-likely decisions and original field updates.
 */
int t64v_original_board_worker_epilogue(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *global_event,
    int16_t original_rom_mode_threshold,
    uint8_t original_bio_valid,
    int16_t original_bio_value);
#endif
