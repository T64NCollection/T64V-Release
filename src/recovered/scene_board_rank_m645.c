#include "scene_board_rank_m645.h"
#include "marked_rows.h"
#include "scene_game_draw_m630.h"
#include <string.h>

static void pair(T64VBoardRankM645 *r, uint32_t op, uint32_t arg)
{
    r->words[r->word_count++] = op;
    r->words[r->word_count++] = arg;
    r->next_cursor += 8;
}

int t64v_board_rank_m645(const uint8_t *board, size_t board_size,
                        int (*read_word)(void *, uint32_t, uint32_t *), void *ctx,
                        uint32_t cursor, T64VBoardRankM645 *out)
{
    if (!board || board_size < 2292 || !out || (cursor & 7U)) return -1;
    T64VBoardRankM645 result = {.next_cursor = cursor};
    int rank = t64v_read_be16(board + 776);
    if (rank) {
        uint32_t image;
        if (rank < 1 || rank > 4 || !read_word || cursor > UINT32_MAX - sizeof(result.words) ||
            read_word(ctx, 0x800de04cU + 4U * (unsigned)rank, &image) ||
            (image & 3U) || image < 0x80000000U || image > 0x80400000U - 6528U) return -1;

        int x = t64v_read_be16(board + 796) + 4 * t64v_read_be16(board + 884) - 22;
        pair(&result, 0x06000000, 0x80045a48);
        for (unsigned strip = 0; strip < 3; ++strip) {
            int top = 32 * (int)strip;
            int height = strip == 2 ? 4 : 32;
            uint32_t tile = strip == 2 ? 0x8060 : 0x14060;
            pair(&result, 0xfd100000, image + 3072U * strip);
            pair(&result, 0xf5100000, 0x07000000U | tile);
            pair(&result, 0xe6000000, 0);
            pair(&result, 0xf3000000, strip == 2 ? 0x070bf0ab : 0x075ff0ab);
            pair(&result, 0xf5101800, tile);
            pair(&result, 0xf2000000, strip == 2 ? 0x000bc00c : 0x000bc07c);
            T64VRectPacketM630 rect;
            if (t64v_rect_packet_m630(result.next_cursor, x, top, x + 47, top + height - 1,
                                      4096, 1024, &rect)) return -1;
            memcpy(result.words + result.word_count, rect.words, sizeof(rect.words));
            result.word_count += 6;
            result.next_cursor = rect.next_cursor;
        }
        pair(&result, 0x06000000, 0x80045aa0);
    }
    *out = result;
    return 0;
}
