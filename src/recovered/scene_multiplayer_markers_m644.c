#include "scene_multiplayer_markers_m644.h"
#include "scene_game_draw_m630.h"
#include "marked_rows.h"
#include <string.h>

static int list(T64VMultiplayerMarkersM644 *r, uint32_t address)
{
    if ((address & 7U) || address < 0x80000000U || address >= 0x80400000U ||
        r->next_cursor > UINT32_MAX - 8U) return -1;
    r->words[r->word_count++] = 0x06000000;
    r->words[r->word_count++] = address;
    r->next_cursor += 8;
    return 0;
}

static int rect(T64VMultiplayerMarkersM644 *r, int x, int y, int dx, int dy, int step)
{
    T64VRectPacketM630 packet;
    if (t64v_rect_packet_m630(r->next_cursor, x, y, x + dx, y + dy, step, 1024, &packet)) return -1;
    memcpy(r->words + r->word_count, packet.words, sizeof(packet.words));
    r->word_count += 6;
    r->next_cursor = packet.next_cursor;
    return 0;
}

static int row(T64VMultiplayerMarkersM644 *r, int count, uint32_t texture, int x, int y, int stride)
{
    if (!count) return 0;
    if (list(r, texture)) return -1;
    for (int i = 0; i < count && i < 8; ++i) {
        if (rect(r, x, y, 3, 5, 4096)) return -1;
        x += stride;
    }
    return 0;
}

static int badge(T64VMultiplayerMarkersM644 *r, unsigned slot, const uint8_t flags[4],
                 const uint32_t textures[4], int x, int y)
{
    /* Four ROM list pointers at 80045DD8, one per controller slot. */
    static const uint32_t colors[] = {0x80045cd8, 0x80045d18, 0x80045d58, 0x80045d98};
    return list(r, flags[slot] ? 0x800462f8 : 0x800462d8) ||
           list(r, colors[slot]) || rect(r, x, y, 21, 8, 1024) ||
           list(r, textures[slot]) || rect(r, x, y, 21, 8, 1024);
}

int t64v_multiplayer_markers_m644(const uint8_t *scene, size_t scene_size,
                                 const uint8_t *board, size_t board_size,
                                 const uint8_t player_flags[4], const uint32_t command_table[10],
                                 uint32_t cursor, T64VMultiplayerMarkersM644 *out)
{
    if (!scene || scene_size < 360 || !out || (cursor & 7U)) return -1;
    T64VMultiplayerMarkersM644 result = {.next_cursor = cursor};
    if (t64v_read_be16(scene + 4) >= 2) {
        if (!board || board_size < 2292 || !player_flags || !command_table) return -1;
        int x = t64v_read_be16(board + 796);
        int right = x + 8 * t64v_read_be16(board + 884);
        int bottom = t64v_read_be16(board + 798) + 8 * t64v_read_be16(board + 886);
        unsigned first = (unsigned)t64v_read_be16(board + 770) & 3U;
        unsigned second = (unsigned)t64v_read_be16(board + 774) & 3U;
        if (list(&result, 0x80045a48) ||
            row(&result, t64v_read_be16(board + 768), command_table[0], x + 1, bottom + 2, 5) ||
            row(&result, t64v_read_be16(board + 772), command_table[1], right - 5, bottom + 9, -5) ||
            list(&result, 0x80045aa0) ||
            badge(&result, first, player_flags, command_table + 2, right - 21, bottom + 1) ||
            badge(&result, second, player_flags, command_table + 6, x, bottom + 9)) return -1;
    }
    *out = result;
    return 0;
}
