#include "scene_board_overlay_m639.h"
#include "scene_game_draw_m630.h"
#include "marked_rows.h"
#include <string.h>

static void pair(T64VBoardOverlayM639 *r, uint32_t op, uint32_t arg)
{
    r->words[r->word_count++] = op;
    r->words[r->word_count++] = arg;
}

/* The narrow and multiplayer layouts share the same tile and load settings. */
static void texture_setup(T64VBoardOverlayM639 *r, uint32_t texture, int wide)
{
    pair(r, 0x06000000, 0x80045a48);
    pair(r, 0xba000e02, 0x8000);
    pair(r, 0xfd100000, texture + 0x800);
    pair(r, 0xe8000000, 0);
    pair(r, 0xf5000100, 0x07000000);
    pair(r, 0xe6000000, 0);
    pair(r, 0xf0000000, 0x073fc000);
    pair(r, 0xe7000000, 0);
    pair(r, 0xe7000000, 0);
    pair(r, 0xfd100000, wide ? 0x800dda38 : texture);
    pair(r, 0xf5100000, wide ? 0x0701c040 : 0x07010070);
    pair(r, 0xe6000000, 0);
    pair(r, 0xf3000000, wide ? 0x07307400 : 0x073ff080);
    pair(r, 0xe7000000, 0);
    pair(r, wide ? 0xf5080400 : 0xf5082000, wide ? 0x0001c040 : 0x00010070);
    pair(r, 0xf2000000, wide ? 0x0003c180 : 0x001fc03c);
}

static int valid_list(uint32_t addr)
{
    return addr >= 0x80000000U && addr < 0x80400000U && !(addr & 7U);
}

int t64v_board_overlay_m639(const uint8_t *scene, size_t scene_size,
                            const uint8_t *board, size_t board_size,
                            uint32_t cached_setup, uint32_t texture,
                            uint32_t cursor, T64VBoardOverlayM639 *out)
{
    if (!scene || scene_size < 360 || !board || board_size < 2292 ||
        !out || (cursor & 7U)) return -1;
    int single = t64v_read_be16(scene + 4) < 2;
    uint32_t frame = t64v_read_be32(board + 12);
    uint32_t single_list = t64v_read_be32(board + 16);
    if (!valid_list(frame) || (single && !valid_list(single_list))) return -1;

    T64VBoardOverlayM639 result = {0};
    if (cached_setup != 0x80045b78U) pair(&result, 0x06000000, 0x80045b78);
    pair(&result, 0x06000000, frame);
    if (single) pair(&result, 0x06000000, single_list);
    if (single || t64v_read_be16(board + 782)) {
        if (!valid_list(texture) || texture > 0x803ff7ffU) return -1;
        int width = t64v_read_be16(board + 884);
        int wide = single && width >= 11;
        texture_setup(&result, texture, wide);
        int left = single ? t64v_read_be16(board + 796) + 8 * width + (wide ? 5 : 7) : 111;
        int top = single ? (wide ? 130 : 212) : 22;
        int bottom = single ? 226 : 36;
        if (cursor > UINT32_MAX - result.word_count * 4U) return -1;
        T64VRectPacketM630 rect;
        if (t64v_rect_packet_m630(cursor + result.word_count * 4U, left, top,
                left + (wide ? 14 : 96), bottom, 4096, 1024, &rect)) return -1;
        memcpy(result.words + result.word_count, rect.words, sizeof(rect.words));
        result.word_count += 6;
    }
    if (cursor > UINT32_MAX - result.word_count * 4U) return -1;
    result.next_cursor = cursor + result.word_count * 4U;
    *out = result;
    return 0;
}
