#ifndef T64V_SCENE_MULTIPLAYER_MARKERS_M644_H
#define T64V_SCENE_MULTIPLAYER_MARKERS_M644_H
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t words[140], word_count, next_cursor;
} T64VMultiplayerMarkersM644;

/* 8001B1E0..8001B594. player_flags[i] is byte +810 of the board at
 * 800DEB88[i]. command_table is the ten Context A display-list pointers
 * in M615 order (two marker lists followed by two banks of four). */
int t64v_multiplayer_markers_m644(const uint8_t *scene, size_t scene_size,
                                 const uint8_t *board, size_t board_size,
                                 const uint8_t player_flags[4], const uint32_t command_table[10],
                                 uint32_t cursor, T64VMultiplayerMarkersM644 *out);
#endif
