#ifndef T64V_SCENE_BOARD_RANK_M645_H
#define T64V_SCENE_BOARD_RANK_M645_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t words[58], word_count, next_cursor;
} T64VBoardRankM645;

/* Original 8001B594..8001B7D4. The rank in board+776 selects one of
 * four 48x68 RGBA16 images through the resident Context A guest table. */
int t64v_board_rank_m645(const uint8_t *board, size_t board_size,
                        int (*read_word)(void *, uint32_t, uint32_t *), void *ctx,
                        uint32_t cursor, T64VBoardRankM645 *out);
#endif
