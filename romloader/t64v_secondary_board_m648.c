#include "t64v_secondary_board_m648.h"
#include "../src/recovered/scene_game_draw_m630.h"
#include "../src/recovered/marked_rows.h"
#include <string.h>

int t64v_secondary_assets_m648(T64VRom *rom, T64VSecondaryAssetsM648 *out)
{
    if (!out || !rom || !rom->fully_verified) return -1;
    T64VSecondaryAssetsM648 assets = {0};
    const uint32_t bias = 0x7ffff400;
    uint8_t entries[26 * 8];
    if (t64v_rom_read(rom, 0x800467b8U-bias, entries, sizeof(entries))) return -1;
    for (unsigned i = 0; i < 26; ++i) {
        const uint8_t *entry = entries + i*8;
        uint32_t address = t64v_read_be32(entry);
        if (address < bias) return -1;
        T64VSecondaryFrameM648 *f = &assets.frames[i];
        f->x = t64v_read_be16(entry+4);
        f->y = t64v_read_be16(entry+6);
        for (;;) {
            uint8_t tile[16];
            if (t64v_rom_read(rom, address-bias, tile, sizeof(tile))) return -1;
            if (t64v_read_be32(tile) & 0x80000000U) break;
            if (f->count >= 4) return -1;
            memcpy(f->tiles[f->count++], tile, sizeof(tile));
            address += sizeof(tile);
        }
    }
    *out = assets;
    return 0;
}

static void pair(T64VSecondaryDrawM648 *r, uint32_t op, uint32_t arg)
{
    r->words[r->word_count++] = op;
    r->words[r->word_count++] = arg;
    r->next_cursor += 8;
}

static void rect(T64VSecondaryDrawM648 *r, int x, int y, int w, int h)
{
    T64VRectPacketM630 packet;
    /* The complete frame size is checked before the first emission. */
    t64v_rect_packet_m630(r->next_cursor, x, y, x+w-1, y+h-1, 4096, 1024, &packet);
    memcpy(r->words+r->word_count, packet.words, sizeof(packet.words));
    r->word_count += 6;
    r->next_cursor = packet.next_cursor;
}

static unsigned mask_bits(unsigned size)
{
    unsigned bits = 1;
    while ((1U << bits) < size) ++bits;
    return bits;
}

int t64v_secondary_board_m648(const uint8_t *board, size_t board_size,
                             const T64VSecondaryAssetsM648 *assets, const T64VBootTablesM617 *textures,
                             const uint32_t atlas_lists[3], uint32_t cursor, T64VSecondaryDrawM648 *out)
{
    if (!board || board_size < 2292 || !out || (cursor & 7U)) return -1;
    T64VSecondaryDrawM648 r = {.next_cursor = cursor};
    int frame = t64v_read_be16(board+778) - 2;
    if (board[788] && frame >= 0) {
        if (frame >= 26 || !assets || !textures || !atlas_lists) return -1;
        const T64VSecondaryFrameM648 *f = &assets->frames[frame];
        const T64VBootRepackM616 *t = &textures->texture[frame];
        uint32_t image = textures->guest[frame];
        if (f->count > 4 || cursor > UINT32_MAX - (42U + 18U*f->count)*4U ||
            !t->width || t->width > 56 || !t->height || t->height > 122 ||
            t->payload_bytes > sizeof(t->payload) || t->width*t->height >= t->payload_bytes ||
            (image & 3U) || image < 0x80000000U || image > 0x80400000U-t->payload_bytes) return -1;
        int center = t64v_read_be16(board+796) + 4*t64v_read_be16(board+884);
        for (unsigned i = 0; i < 3; ++i) {
            uint32_t list = atlas_lists[i];
            if ((list & 7U) || list < 0x80000000U || list >= 0x80400000U) return -1;
            pair(&r, 0x06000000, list);
            rect(&r, center-42 + (int)i*32, 71, i == 2 ? 20 : 32, 57);
        }
        uint32_t pixels = t->width*t->height;
        pair(&r, 0xe7000000, 0);
        pair(&r, 0xba000e02, 0x8000);
        pair(&r, 0xfd100000, image+pixels);
        pair(&r, 0xe8000000, 0);
        pair(&r, 0xf5000100, 0x07000000);
        pair(&r, 0xe6000000, 0);
        pair(&r, 0xf0000000, 0x073fc000);
        pair(&r, 0xe7000000, 0);
        pair(&r, 0xe7000000, 0);
        for (unsigned i = 0; i < f->count; ++i) {
            const uint8_t *tile = f->tiles[i];
            uint32_t offset = t64v_read_be32(tile);
            unsigned w = (uint16_t)t64v_read_be16(tile+8), h = (uint16_t)t64v_read_be16(tile+10);
            if (!w || w > t->width || !h || h > t->height || offset > pixels || w*h > pixels-offset) return -1;
            unsigned masks = mask_bits(w)*16U + (mask_bits(h)<<14);
            unsigned units = ((w*h+1)/2)-1;
            unsigned line = w/8 ? w/8 : 1;
            pair(&r, 0xfd100000, image+offset);
            pair(&r, 0xf5100000, 0x07000000U | masks);
            pair(&r, 0xe6000000, 0);
            pair(&r, 0xf3000000, 0x07000000U | ((units > 2047 ? 2047 : units)<<12) |
                                  ((line+2047)/line));
            pair(&r, 0xf5080000U | (((w+7)/8)<<9), masks);
            pair(&r, 0xf2000000, ((w-1)<<14) | ((h-1)<<2));
            rect(&r, center-75 + f->x + t64v_read_be16(tile+4), 92 + f->y + t64v_read_be16(tile+6),
                 t64v_read_be16(tile+12), t64v_read_be16(tile+14));
        }
    }
    *out = r;
    return 0;
}
