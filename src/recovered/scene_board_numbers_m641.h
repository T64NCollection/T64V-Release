#ifndef T64V_SCENE_BOARD_NUMBERS_M641_H
#define T64V_SCENE_BOARD_NUMBERS_M641_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    /* Setup plus at most 2 ten-digit words and 3 five-digit halfwords. */
    uint32_t words[282], word_count, next_cursor;
} T64VBoardNumbersM641;

/* Original board draw 8001AE14..8001AF90. read_word resolves the
 * resident Context C small glyph display lists via the M625 convention. */
int t64v_board_numbers_m641(const uint8_t *board, size_t board_size,
                            int (*read_word)(void *, uint32_t, uint32_t *),
                            void *ctx, uint32_t cursor, T64VBoardNumbersM641 *out);
int t64v_board_numbers_scratch_m649(const uint8_t *,size_t,
    int (*)(void *,uint32_t,uint32_t *),void *,const uint8_t [32],uint32_t,
    T64VBoardNumbersM641 *,uint8_t [32]);
#endif
