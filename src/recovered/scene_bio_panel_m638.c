#include "scene_bio_panel_m638.h"
#include "scene_game_draw_m630.h"
#include "marked_rows.h"
#include <string.h>

typedef struct { int left, top, right, bottom; } PanelEdge;

int t64v_bio_panel_m638(const uint8_t *scene, size_t scene_size,
                        const uint8_t *board, size_t board_size,
                        uint32_t cursor, T64VBioPanelM638 *out)
{
    static const PanelEdge single[] = {
        {37,141,89,143}, {37,191,89,193}, {37,143,39,191}, {87,143,89,191}
    };
    static const PanelEdge split[] = {
        {110,86,210,88}, {110,136,210,138}, {110,88,111,136},
        {209,88,210,136}, {159,88,161,136}
    };
    if (!scene || scene_size < 360 || !board || board_size < 2292 ||
        !out || (cursor & 7U)) return -1;

    T64VBioPanelM638 result = {.next_cursor = cursor};
    if (t64v_read_be16(board + 742) == 2) {
        int single_panel = t64v_read_be16(scene + 4) < 2;
        if (single_panel || t64v_read_be16(board + 782)) {
            const PanelEdge *edges = single_panel ? single : split;
            size_t count = single_panel ? sizeof(single)/sizeof(*single) : sizeof(split)/sizeof(*split);
            if (cursor > UINT32_MAX - 8U) return -1;
            result.words[0] = 0x06000000U;
            result.words[1] = 0x80045b98U;
            result.word_count = 2;
            result.next_cursor += 8;
            for (size_t i = 0; i < count; ++i) {
                T64VRectPacketM630 packet;
                if (t64v_rect_packet_m630(result.next_cursor, edges[i].left, edges[i].top,
                        edges[i].right, edges[i].bottom, 0, 0, &packet)) return -1;
                memcpy(result.words + result.word_count, packet.words, sizeof(packet.words));
                result.word_count += 6;
                result.next_cursor = packet.next_cursor;
            }
        }
    }
    *out = result;
    return 0;
}
