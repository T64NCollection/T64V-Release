#include "scene_join_render_m729.h"
#include "marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../romloader/t64v_join_setup_internal.h"

/* Two headings, slot-zero setup, then at most three calls per slot. */
_Static_assert(T64V_JOIN_RENDER_MAX_M729 == 2U + 1U + 4U * 3U,
               "join request capacity must cover every source branch");

static void append(T64VJoinRenderRequestM729 *q, uint32_t kind,
                   uint32_t a1, uint32_t a2, uint32_t a3,
                   uint32_t stack16, uint32_t stack20)
{
    q->commands[q->count++] = (T64VJoinRenderCommandM729){
        kind, {a1, a2, a3, stack16, stack20}
    };
}

static void text(T64VJoinRenderRequestM729 *q, uint32_t string,
                 uint32_t x, uint32_t y, uint32_t rgba)
{
    append(q, T64V_JOIN_RENDER_TEXT_M729, string, x, y, 2U, rgba);
}

int t64v_original_join_render_m729(const uint8_t *s, size_t bytes,
                                  T64VJoinRenderRequestM729 *out)
{
    if (bytes < 360U)
        return -1;
    const T64VBoardBuffer regions[] = {{s, 360U}, {out, sizeof(*out)}};
    if (!t64v_board_buffers_disjoint(regions, 2U))
        return -1;
    if (!t64v_join_setup_selected(s) || t64v_read_be16(s + 42) != 1)
        return -1;

    /* Pointer-table entries from 0x80047268 and the first two words of
     * each 0x80047C68 entry's pointee. These are ROM locators, not copied
     * labels, values, glyphs or other asset data. Each category
     * uses the same per-slot lists with its own setting values. */
    static const uint32_t labels[4] = {
        0x800471A8U, 0x800471D8U, 0x80047208U, 0x80047238U
    };
    static const uint32_t levels[4] = {
        0x80047278U, 0x800474E8U, 0x80047758U, 0x800479C8U
    };
    static const uint32_t heights[4] = {
        0x80047478U, 0x800476E8U, 0x80047958U, 0x80047BC8U
    };
    const unsigned category = (unsigned)t64v_read_be16(s + 40);
    const int bio = category == 2U;
    const unsigned level_offset = t64v_join_level_offset(s);
    T64VJoinRenderRequestM729 q = {0};

    /* Original top dispatch 0x80024084, multiplayer branch 0x80024268.
     * The four real slot calls are at 0x800242F4/308/31C/330. */
    append(&q, T64V_JOIN_RENDER_LIST_M729,
           0x80046BF8U + 48U * category, 255U, UINT32_MAX, 1U, 0U);
    append(&q, T64V_JOIN_RENDER_LIST_M729,
           bio ? 0x80046D68U : 0x80046D38U, 255U, UINT32_MAX, 1U, 0U);
    for (unsigned slot = 0; slot < 4U; ++slot) {
        const uint8_t *p = s + 72U + 64U * slot;
        unsigned flags = p[63];
        uint32_t x = 63U + 65U * slot;
        if (slot == 0U)
            append(&q, T64V_JOIN_RENDER_SETUP_DL_M729,
                   0x06000000U, 0x80045AA0U, 0U, 0U, 0U);

        /* Original 0x80022EDC..0x8002318C: test priority is 8,4,2,1.
         * Higher bits do not affect drawing. Inactive row/value bytes
         * are not read or validated; the original ignores them. */
        if (flags & 8U) {
            text(&q, 0x8004B84CU, x, 128U, 0x7F7F7FFFU);
        } else if (flags & 4U) {
            text(&q, 0x8004B854U, x, 137U, 0x9FFF9FFFU);
            text(&q, 0x8004B85CU, x, 154U, 0x9FFF9FFFU);
        } else if (flags & 2U) {
            unsigned row = p[62], level = p[level_offset], height = p[level_offset + 1U];
            if (row > 1U || level > 30U || height > 5U)
                return -1;
            append(&q, T64V_JOIN_RENDER_LIST_M729,
                   labels[slot], 255U, UINT32_MAX, row, 0U);
            append(&q, T64V_JOIN_RENDER_VALUE_M729,
                   levels[slot], row ^ 1U, level, 0U, 0U);
            append(&q, T64V_JOIN_RENDER_VALUE_M729,
                   heights[slot], row & 1U, height, 0U, 0U);
        } else if (flags & 1U) {
            text(&q, 0x8004B864U, x, 128U, 0xFF9F9FFFU);
            text(&q, 0x8004B86CU, x, 145U, 0xFF9F9FFFU);
            text(&q, 0x8004B870U, x, 162U, 0xFF9F9FFFU);
        } else {
            text(&q, 0x8004B878U, x, 137U, 0x7F7F7F7FU);
            text(&q, 0x8004B87CU, x, 154U, 0x7F7F7F7FU);
        }
    }
    *out = q;
    return 0;
}
