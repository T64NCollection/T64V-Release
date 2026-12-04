#ifndef T64V_SCENE_BOARD_WINS_M646_H
#define T64V_SCENE_BOARD_WINS_M646_H
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t word_count, next_cursor; } T64VBoardWinsM646;

/* Board draw 8001B7D4..8001BBFC. image is the resident guest pointer
 * from 800DE060. Capacity is measured in 32-bit words. A zero win count
 * requires no output words. Errors leave both outputs untouched. */
int t64v_board_wins_m646(const uint8_t *scene, size_t scene_size,
                        const uint8_t *board, size_t board_size, uint32_t image,
                        uint32_t cursor, uint32_t *words, size_t capacity,
                        T64VBoardWinsM646 *out);
#endif
