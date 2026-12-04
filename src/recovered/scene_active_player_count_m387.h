#ifndef T64V_SCENE_ACTIVE_PLAYER_COUNT_M387_H
#define T64V_SCENE_ACTIVE_PLAYER_COUNT_M387_H
#include <stddef.h>
#include <stdint.h>

/* Exact original Japanese Tetris 64 scene init fragment
 * PC0x80012A6C..0x80012AB4: count low four active-player bits
 * in signed scene+0x40, store BE16 count at scene+0x04.
 *
 * This is only the count fragment, NOT complete original game-mode
 * scene init, original source A-Type gameplay Hz, or mode mapping.
 * Returns 0 success or -1 invalid inputs with NO mutation.
 */
int t64v_original_scene_active_count_fragment_m387(
    uint8_t *scene, size_t scene_bytes);

#endif
