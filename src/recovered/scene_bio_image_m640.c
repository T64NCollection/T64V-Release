#include "scene_bio_image_m640.h"
#include "marked_rows.h"
#include "scene_game_draw_m630.h"
#include <string.h>

static void pair(T64VBioImageM640 *r, uint32_t op, uint32_t arg)
{
    r->words[r->word_count++] = op;
    r->words[r->word_count++] = arg;
}

static void tile(T64VBioImageM640 *r, uint32_t image, uint32_t load_tile,
                 uint32_t block, uint32_t render_op, uint32_t render_tile, uint32_t size)
{
    pair(r, 0xfd100000, image);
    pair(r, 0xf5100000, load_tile);
    pair(r, 0xe6000000, 0);
    pair(r, 0xf3000000, block);
    pair(r, render_op, render_tile);
    pair(r, 0xf2000000, size);
}

/* Caller reserves space for the entire Bio path before emitting any words. */
static void rect(T64VBioImageM640 *r, int x, int y, int right, int bottom)
{
    T64VRectPacketM630 packet;
    t64v_rect_packet_m630(r->next_cursor + r->word_count * 4U,
                          x, y, right, bottom, 4096, 1024, &packet);
    memcpy(r->words + r->word_count, packet.words, sizeof(packet.words));
    r->word_count += 6;
}

static void frame(T64VBioImageM640 *r, int x, int y, int side, uint32_t image)
{
    int right = x + side - 1, bottom = y + side - 1;
    tile(r, image, 0x07004020, 0x07007800, 0xf5100200, 0x4020, 0xc004);
    rect(r, x, y, right, y);
    rect(r, x, bottom, right, bottom);
    rect(r, x, y + 1, x, bottom - 1);
    rect(r, right, y + 1, right, bottom - 1);
}

int t64v_bio_image_m640(const uint8_t *scene, size_t scene_size,
                        const uint8_t *board, size_t board_size,
                        int (*read_word)(void *, uint32_t, uint32_t *), void *ctx,
                        uint32_t cursor, T64VBioImageM640 *out)
{
    /* Base pointers and frame counts from 80045A2C and 80045A20. */
    static const uint32_t bases[] = {0x800dd560, 0x800dd628, 0x800dd6a0,
                                     0x800dd708, 0x800dd758, 0x800dd7a0};
    static const int counts[] = {50, 30, 25, 20, 18, 15};
    if (!scene || scene_size < 360 || !board || board_size < 2292 ||
        !out || (cursor & 7U)) return -1;
    T64VBioImageM640 r = {.next_cursor = cursor};
    if (t64v_read_be16(board + 742) != 2) {
        *out = r;
        return 0;
    }
    int family = t64v_read_be16(board + 758), index = t64v_read_be16(board + 762);
    uint32_t image;
    if (!read_word || family < 0 || family >= 6 || index < 0 || index >= counts[family] ||
        cursor > UINT32_MAX - sizeof(r.words) ||
        read_word(ctx, bases[family] + 4U * (uint32_t)index, &image) ||
        (image & 7U) || image < 0x80000000U || image > 0x80400000U - 2816U) return -1;

    int single = t64v_read_be16(scene + 4) < 2;
    int x = single ? 39 : (t64v_read_be16(board + 782) ? 111 : 161);
    int y = single ? 143 : 88;
    pair(&r, 0x06000000, 0x80045a48);
    pair(&r, 0xba000e02, 0x8000);
    pair(&r, 0xfd100000, image + 2304);
    pair(&r, 0xe8000000, 0);
    pair(&r, 0xf5000100, 0x07000000);
    pair(&r, 0xe6000000, 0);
    pair(&r, 0xf0000000, 0x073fc000);
    pair(&r, 0xe7000000, 0);
    pair(&r, 0xe7000000, 0);
    tile(&r, image, 0x07018050, 0x072ff200, 0xf5080800, 0x18050, 0x7c0bc);
    rect(&r, x, y, x + 31, y + 47);
    tile(&r, image + 1536, 0x07018040, 0x0717f400, 0xf5080400, 0x18040, 0x3c0bc);
    rect(&r, x + 32, y, x + 47, y + 47);
    pair(&r, 0xe7000000, 0);
    pair(&r, 0xba000e02, 0);
    pair(&r, 0xe7000000, 0);
    frame(&r, x, y, 48, 0x80045a00);
    frame(&r, x + 1, y + 1, 46, 0x80045a10);
    r.next_cursor += r.word_count * 4U;
    *out = r;
    return 0;
}
