#ifndef T64V_BOARD_EPILOGUE_ROM_H
#define T64V_BOARD_EPILOGUE_ROM_H
#include "t64v_rom_reader.h"
#include "../src/recovered/marked_rows.h"
#include <stdint.h>

/*
 * Original common board-worker N64 0x80012F94..0x800132B0
 * AFTER the nine-way original state dispatch.
 * Source original LH at 0x80045A20 + 2*board[+0x2F6]
 * reads the owner-ROM mode progression threshold ONLY
 * on source +0x2E6==2 and elapsed +0x2FC.
 *
 * bio_valid and bio_value are ORIGINAL MUTABLE N64 runtime
 * Bio-record state (original RAM 0x8004E470+
 * 44*board+0x312, flag+0x27 and signed value+0x24),
 * NOT read from Nintendo ROM or source-bundled assets.
 *
 * Original global_event is source N64 0x800DEB98.
 * Full owner-ROM SHA-256 verification REQUIRED even when
 * a timer branch does not consult owner table that tick.
 *
 * Invalid table index or I/O fails BEFORE ANY source
 * board or global state mutation. No original ROM
 * table bytes embedded in native sources/VPK.
 */
int t64v_rom_board_worker_epilogue(
    T64VRom *rom,
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *global_event,
    uint8_t original_bio_valid,
    int16_t original_bio_value);
#endif
