#ifndef T64V_SCOREBOARD_INIT_M410_H
#define T64V_SCOREBOARD_INIT_M410_H
#include "marked_rows.h"
#include <stddef.h>
#include <stdint.h>

/* Original Japanese Nintendo64 source 0x800155A0..0x80015620.
 * Called by original board-scene init at 0x80012B88 (a1=1)
 * and original board reset at 0x80012E5C (a1=0).
 *
 * Source uses original mutable global signed scene mode at
 * N64 0x800DEA24 and mutable original records base 0x800DFA24,
 * selecting a saved record by category*120+raw_mode*40.
 * Record table is *scene/save RAM* supplied by caller, NOT ROM
 * media and NOT an invented scoring coefficient.
 *
 * Existing target and display reset iff original flag nonzero.
 * Pending award +0x2DC and display-animation gate+0x2E0
 * always reset. Signed source gate determines record+0x2CC:
 * scene_mode>=2 =>0; scene_mode<2/raw_mode0 =>0;
 * scene_mode<2/raw_mode!=0/flag!=0 => saved record from RAM;
 * scene_mode<2/raw_mode!=0/flag==0 => KEEP previous record.
 * Always copy record+0x2CC to display high-water+0x2D0.
 *
 * On invalid pointers/table bounds/category/source index, refuse
 * atomically; original unchecked N64 might access outside memory.
 * Returns 0 on supported native emulation, -1 on invalid input.
 */
int t64v_original_scoreboard_init_m410(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int original_fresh_game_flag,
    int16_t original_global_mode,
    const uint8_t *original_saved_record_ram,
    size_t original_saved_record_ram_bytes);
#endif
