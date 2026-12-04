#include "scene_board_numbers_m641.h"
#include "scene_game_draw_m630.h"
#include "marked_rows.h"
#include <stdio.h>
#include <string.h>

typedef int (*ReadWord)(void *, uint32_t, uint32_t *);

static int number(T64VBoardNumbersM641 *r, int value, int y, ReadWord read_word, void *ctx, uint8_t *scratch)
{
    char text[12];
    int length = snprintf(text, sizeof(text), "%d", value);
    if (length < 1 || (size_t)length >= sizeof(text)) return -1;
    if (scratch) memcpy(scratch,text,(size_t)length+1U);
    /* Alignment mode zero measures the entire string. A minus sign
     * advances one cell but has no glyph in the source lookup table. */
    int x = 99 - length * 8, previous = -1;
    for (int i = 0; i < length; ++i, x += 8) {
        if (text[i] == '-') continue;
        int digit = text[i] - '0';
        if (digit != previous) {
            uint32_t list;
            if (!read_word || read_word(ctx, 0x800de7d4U + (unsigned)digit * 4U, &list) ||
                (list & 7U) || list < 0x80000000U || list >= 0x80400000U ||
                r->next_cursor > UINT32_MAX - 8U) return -1;
            r->words[r->word_count++] = 0x06000000;
            r->words[r->word_count++] = list;
            r->next_cursor += 8;
            previous = digit;
        }
        T64VRectPacketM630 packet;
        if (t64v_rect_packet_m630(r->next_cursor, x, y, x + 7, y + 7,
                                  4096, 1024, &packet)) return -1;
        memcpy(r->words + r->word_count, packet.words, sizeof(packet.words));
        r->word_count += 6;
        r->next_cursor = packet.next_cursor;
    }
    return 0;
}

static int signed_word(const uint8_t *field)
{
    uint32_t bits = t64v_read_be32(field);
    return bits <= INT32_MAX ? (int)bits : -1 - (int)(UINT32_MAX - bits);
}

static int numbers(const uint8_t *board, size_t board_size,
                            ReadWord read_word, void *ctx,
                            uint32_t cursor, T64VBoardNumbersM641 *out, uint8_t *scratch)
{
    if (!board || board_size < 2292 || !out || (cursor & 7U) ||
        cursor > UINT32_MAX - 8U) return -1;
    T64VBoardNumbersM641 r = {.words = {0x06000000, 0x80045a48},
                               .word_count = 2, .next_cursor = cursor + 8};
    if (t64v_read_be16(board + 738) &&
        (number(&r, signed_word(board + 720), 31, read_word, ctx, scratch) ||
         number(&r, signed_word(board + 728), 59, read_word, ctx, scratch))) return -1;
    if (t64v_read_be16(board + 812)) {
        int value = t64v_read_be16(board + 816);
        if (number(&r, value > 99 ? 99 : value, 77, read_word, ctx, scratch)) return -1;
    }
    if (t64v_read_be16(board + 750) &&
        number(&r, t64v_read_be16(board + 752), 95, read_word, ctx, scratch)) return -1;
    if (t64v_read_be16(board + 820) &&
        number(&r, t64v_read_be16(board + 826), 113, read_word, ctx, scratch)) return -1;
    *out = r;
    return 0;
}

int t64v_board_numbers_m641(const uint8_t *board, size_t board_size,
                            ReadWord read_word, void *ctx,
                            uint32_t cursor, T64VBoardNumbersM641 *out)
{
    return numbers(board,board_size,read_word,ctx,cursor,out,NULL);
}

int t64v_board_numbers_scratch_m649(const uint8_t *board,size_t board_size,
    ReadWord read_word,void *ctx,const uint8_t initial[32],uint32_t cursor,
    T64VBoardNumbersM641 *out,uint8_t final[32])
{
    if(!initial||!final)return -1;
    uint8_t scratch[32];memcpy(scratch,initial,32);
    int rc=numbers(board,board_size,read_word,ctx,cursor,out,scratch);
    if(!rc)memcpy(final,scratch,32);
    return rc;
}
