#include "scene_board_wins_m646.h"
#include "scene_game_draw_m630.h"
#include "marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>

int t64v_board_wins_m646(const uint8_t *scene, size_t scene_size,
                        const uint8_t *board, size_t board_size, uint32_t image,
                        uint32_t cursor, uint32_t *words, size_t capacity,
                        T64VBoardWinsM646 *out)
{
    if (!board || board_size < 2292 || !out || (cursor & 7U)) return -1;
    int wins = t64v_read_be16(board + 766);
    uint32_t count = wins > 0 ? (uint32_t)wins : 0;
    uint32_t needed = wins ? 16U + 6U * count : 0;
    const T64VBoardBuffer buffers[] = {
        {board, 2292}, {scene, wins ? 360U : 0U}, {words, needed * 4U}, {out, sizeof(*out)}
    };
    if (capacity < needed || cursor > UINT32_MAX - needed * 4U ||
        !t64v_board_buffers_disjoint(buffers, 4)) return -1;
    if (wins) {
        if (scene_size < 360 || (image & 3U) || image < 0x80000000U ||
            image > 0x80400000U - 3072U) return -1;
        int compact = t64v_read_be16(scene + 4) >= 3;
        unsigned tile_width = compact ? 8U : 16U;
        uint32_t port = (uint32_t)t64v_read_be16(board + 786);
        uint32_t u = port * tile_width * 4U;
        uint32_t start = ((u & 0xfffU) << 12) | (compact ? 0U : 0x20U);
        uint32_t end = (((u + 4U * (tile_width-1U)) & 0xfffU) << 12) | (compact ? 0x1cU : 0x5cU);
        uint32_t tile = compact ? 0xf5100400U : 0xf5100800U;
        uint32_t mode = compact ? 0xc030U : 0x10040U;
        const uint32_t setup[] = {
            0x06000000, 0x80045a48, 0xfd10003f, image,
            tile, 0x07000000U | mode, 0xe6000000, 0,
            0xf4000000U | start, 0x07000000U | end, tile, mode,
            0xf2000000U | start, end
        };
        memcpy(words, setup, sizeof(setup));
        int left_panel = t64v_read_be16(board + 782) != 0;
        int x = compact ? t64v_read_be16(board + 796) + 8*t64v_read_be16(board + 884) - 9
                        : (left_panel ? 112 : 192);
        int y = compact ? t64v_read_be16(board + 798) + 49 : 49;
        uint32_t i = sizeof(setup)/sizeof(setup[0]);
        for (uint32_t n = 0; n < count; ++n) {
            T64VRectPacketM630 packet;
            /* Alignment and capacity for every packet were checked above. */
            t64v_rect_packet_m630(cursor + 4U*i, x, y, x + (compact ? 7 : 14),
                                  y + (compact ? 7 : 13), 4096, 1024, &packet);
            if (!compact) packet.words[3] = 0x100;
            memcpy(words + i, packet.words, sizeof(packet.words));
            i += 6;
            if (compact) y += 9;
            else x += left_panel ? 16 : -16;
        }
        words[i] = 0x06000000;
        words[i+1] = 0x80045aa0;
    }
    *out = (T64VBoardWinsM646){needed, cursor + needed * 4U};
    return 0;
}
