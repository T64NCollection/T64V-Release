#ifndef T64V_BOARD_MODE_SCENE_INIT_H
#define T64V_BOARD_MODE_SCENE_INIT_H
#include <stddef.h>
#include <stdint.h>
/* Exact original-ROM source 0x80012B78..0x80012B8C ONLY,
 * not the complete board init, score/mode menus, or Nintendo clock.
 * Strictly bounded, fail-atomic scene->board halfword initialization.
 * Caller owns verified source scene and board buffers.
 */
int t64v_original_board_mode_scene_init_fragment(
    uint8_t *board, size_t board_size,
    const uint8_t *scene, size_t scene_size);
#endif
