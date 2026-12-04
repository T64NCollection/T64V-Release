#ifndef T64V_A_TYPE_MODE1_INITIAL_PROGRESS_M386_H
#define T64V_A_TYPE_MODE1_INITIAL_PROGRESS_M386_H
#include <stddef.h>
#include <stdint.h>

/* M386: bounded source-verified ORIGINAL N64 mode1 scene+4<2 branch,
 * PC0x80015624..0x80015774. Input original 0x800DEA20-based
 * decoded scene RAM; original per-player board, both BE halfwords.
 * Note the source uses a scene-RAM byte and not the ROM gravity table.
 * Valid caller RAM is essential and NOT recovered by M384 prototype.
 * 0 success; -1 invalid/unsupported, no board writes on error.
 */
int t64v_original_a_type_mode1_initial_progress_m386(
    uint8_t *board, size_t board_bytes,
    const uint8_t *scene, size_t scene_bytes);
#endif
