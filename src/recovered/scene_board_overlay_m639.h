#ifndef T64V_SCENE_BOARD_OVERLAY_M639_H
#define T64V_SCENE_BOARD_OVERLAY_M639_H
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t words[44], word_count, next_cursor;
} T64VBoardOverlayM639;

/* 8001A420..8001A924. texture is the guest pointer at 800DE048.
 * cached_setup is the display-list state from the grid or piece stage. */
int t64v_board_overlay_m639(const uint8_t *scene, size_t scene_size,
                            const uint8_t *board, size_t board_size,
                            uint32_t cached_setup, uint32_t texture,
                            uint32_t cursor, T64VBoardOverlayM639 *out);
#endif
