#include "t64v_board_labels_m642.h"
#include "../src/recovered/alternate_text_pipeline.h"
#include "../src/recovered/marked_rows.h"
#include <stdio.h>
#include <string.h>

static const struct {
    unsigned offset, size, gate, y;
} rows[] = {
    {0, 12, 738, 14}, {12, 8, 738, 42}, {20, 8, 812, 70},
    {28, 8, 750, 88}, {36, 8, 820, 106}
};

int t64v_board_label_text_m642(T64VRom *rom, T64VBoardLabelTextM642 *out)
{
    T64VBoardLabelTextM642 labels;
    if (!rom || !rom->fully_verified || !out ||
        t64v_rom_read(rom, 0x8004b044U - 0x7ffff400U, labels.bytes, sizeof(labels.bytes))) return -1;
    *out = labels;
    return 0;
}

static void emit(void *ctx, uint32_t address, uint32_t op, uint32_t arg)
{
    T64VBoardLabelsM642 *r = ctx;
    (void)address;
    /* Each row is bounded to size-1 characters; at most four pairs per
     * character plus three color pairs per row and one initial list. */
    r->words[r->word_count++] = op;
    r->words[r->word_count++] = arg;
}

static int draw_label(const uint8_t *str, size_t size, unsigned x, unsigned y,
                      unsigned spacing, unsigned alignment, uint32_t rgba,
                      const T64VTextPreview *font, const uint32_t lists[41],
                      uint32_t cursor, T64VBoardLabelsM642 *r)
{
    const uint8_t *end = memchr(str, 0, size);
    if (!end) return -1;
    for (const uint8_t *p = str; p < end; ++p) {
        if (*p >= sizeof(font->selectors)) return -1;
        unsigned glyph = font->selectors[*p];
        if (glyph > 40) return -1;
        if (glyph && ((lists[glyph] & 7U) || lists[glyph] < 0x80000000U ||
                      lists[glyph] >= 0x80400000U)) return -1;
    }
    T64VAlternateTextCommandState state = {.cursor = cursor + 4U*r->word_count, .color_pending = 1};
    T64VAlternateTextLayout layout;
    if (t64v_alternate_text_pipeline(str, size, font->selectors, sizeof(font->selectors),
            font->widths, sizeof(font->widths), lists, 41, x, y, spacing, alignment, rgba,
            &state, &layout, emit, r) || cursor > UINT32_MAX - 4U*r->word_count) return -1;
    return 0;
}

int t64v_board_labels_m642(const uint8_t *board, size_t board_size,
                          const T64VBoardLabelTextM642 *labels, const T64VTextPreview *font,
                          const uint32_t large_lists[40], uint32_t cursor, T64VBoardLabelsM642 *out)
{
    if (!board || board_size < 2292 || !labels || !font || !font->ready ||
        !large_lists || !out || (cursor & 7U) || cursor > UINT32_MAX - 8U) return -1;
    T64VBoardLabelsM642 r = {.words = {0x06000000, 0x80045aa0}, .word_count = 2};
    /* Source pointer table starts at 800DE72C; selector one is its first entry. */
    uint32_t lists[41] = {0};
    memcpy(lists + 1, large_lists, sizeof(lists) - sizeof(lists[0]));
    for (unsigned i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
        if (!t64v_read_be16(board + rows[i].gate)) continue;
        const uint8_t *str = labels->bytes + rows[i].offset;
        if (draw_label(str, rows[i].size, 28, rows[i].y, 0, 1, UINT32_MAX, font, lists, cursor, &r)) return -1;
    }
    r.next_cursor = cursor + 4U*r.word_count;
    *out = r;
    return 0;
}

int t64v_board_mode_text_m643(T64VRom *rom, T64VBoardModeTextM643 *out)
{
    T64VBoardModeTextM643 text;
    if (!rom || !rom->fully_verified || !out ||
        t64v_rom_read(rom, 0x8004b070U - 0x7ffff400U, text.bytes, sizeof(text.bytes))) return -1;
    *out = text;
    return 0;
}

int t64v_board_mode_label_m643(const uint8_t *scene, size_t scene_size,
                               const uint8_t *board, size_t board_size,
                               const T64VBoardModeTextM643 *modes, const T64VTextPreview *font,
                               const uint32_t large_lists[40], const uint8_t scratch[32],
                               uint32_t cursor, T64VBoardModeLabelM643 *out)
{
    if (!scene || scene_size < 360 || !board || board_size < 2292 ||
        !scratch || !out || (cursor & 7U)) return -1;
    T64VBoardModeLabelM643 result = {0};
    memcpy(result.scratch, scratch, sizeof(result.scratch));
    result.commands.next_cursor = cursor;
    if (t64v_read_be16(scene + 4) < 2) {
        if (!font || !font->ready || !large_lists) return -1;
        int selector = t64v_read_be16(board + 744);
        if (selector >= 0 && selector < 4) {
            if (!modes) return -1;
            memcpy(result.scratch, modes->bytes[selector], 7);
        }
        uint32_t lists[41] = {0};
        memcpy(lists + 1, large_lists, sizeof(lists) - sizeof(lists[0]));
        if (draw_label(result.scratch, sizeof(result.scratch), 28, 210, 0, 1, UINT32_MAX, font, lists,
                       cursor, &result.commands)) return -1;
        result.commands.next_cursor += result.commands.word_count * 4U;
    }
    *out = result;
    return 0;
}

int t64v_board_result_text_m647(T64VRom *rom, T64VBoardResultTextM647 *out)
{
    T64VBoardResultTextM647 text;
    if (!rom || !rom->fully_verified || !out ||
        t64v_rom_read(rom, 0x8004b090U - 0x7ffff400U, text.bytes, sizeof(text.bytes)) ||
        memcmp(text.bytes + 8, "%d", 3)) return -1;
    *out = text;
    return 0;
}

int t64v_board_result_m647(const uint8_t *scene, size_t scene_size,
                           const uint8_t *board, size_t board_size,
                           const T64VBoardResultTextM647 *text, const T64VTextPreview *font,
                           const uint32_t large_lists[40], const uint32_t result_lists[2],
                           const uint8_t scratch[32], uint32_t cursor, T64VBoardModeLabelM643 *out)
{
    if (!scene || scene_size < 360 || !out || !scratch || (cursor & 7U)) return -1;
    T64VBoardModeLabelM643 r = {0};
    memcpy(r.scratch, scratch, sizeof(r.scratch));
    int state = t64v_read_be16(scene + 28);
    if (state == 5 || state == 6 || state == 9) {
        if (!font || !font->ready || !large_lists || (state != 9 && !text)) return -1;
        uint32_t lists[41] = {0};
        memcpy(lists + 1, large_lists, sizeof(lists) - sizeof(lists[0]));
        if (state != 6) {
            if (!board || board_size < 2292 || !result_lists || cursor > UINT32_MAX - 16U) return -1;
            uint32_t list = result_lists[state == 5];
            if ((list & 7U) || list < 0x80000000U || list >= 0x80400000U) return -1;
            r.commands.words[0] = r.commands.words[2] = 0x06000000;
            r.commands.words[1] = list;
            r.commands.words[3] = 0x80045b58;
            r.commands.word_count = 4;
        }
        if (state == 5) {
            uint32_t raw = t64v_read_be32(board + 732);
            int value = raw <= INT32_MAX ? (int)raw : -1 - (int)(UINT32_MAX - raw);
            int n = snprintf((char *)r.scratch, sizeof(r.scratch), "%d", value);
            if (n < 0 || (size_t)n >= sizeof(r.scratch) ||
                draw_label(text->bytes, 8, 160, 152, 1, 2, 0x9fff9fff, font, lists, cursor, &r.commands) ||
                draw_label(r.scratch, n + 1U, 160, 168, 1, 2, 0x9f9fffff, font, lists, cursor, &r.commands)) return -1;
        } else if (state == 6) {
            if (draw_label(text->bytes + 12, 16, 160, 110, 1, 2, 0xff9f9fff, font, lists, cursor, &r.commands) ||
                draw_label(text->bytes + 28, 16, 160, 130, 1, 2, 0xffff9fff, font, lists, cursor, &r.commands)) return -1;
        } else {
            r.scratch[1] = 0;
            for (unsigned i = 0; i < 3; ++i) {
                r.scratch[0] = board[2289 + i];
                if (draw_label(r.scratch, 2, 142 + 18*i, 111, 0, 2, UINT32_MAX,
                               font, lists, cursor, &r.commands)) return -1;
            }
        }
    }
    r.commands.next_cursor = cursor + 4U*r.commands.word_count;
    *out = r;
    return 0;
}
