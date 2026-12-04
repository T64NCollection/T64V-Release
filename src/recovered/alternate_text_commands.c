#include "alternate_text_commands.h"
#include "alternate_texture_rectangle.h"
static void emit(T64VAlternateTextCommandState *s, T64VTextCommandSink sink,
                 void *ctx, uint32_t a, uint32_t b)
{
    sink(ctx, s->cursor, a, b);
    s->cursor += 8U;
}
int t64v_alternate_text_commands(const uint8_t *text, size_t text_size,
    const uint8_t *selectors, size_t selector_size,
    const uint8_t *widths, size_t width_size,
    const uint32_t *texture_lists, size_t texture_count,
    uint32_t spacing_quarters, uint32_t bottom_y, uint32_t top_y,
    uint32_t rgba, T64VAlternateTextCommandState *state,
    T64VTextCommandSink sink, void *context)
{
    size_t n = 0, i;
    uint32_t previous;
    T64VAlternateTextCommandState s;
    if (text == NULL || state == NULL || sink == NULL) return -1;
    previous = state->last_selector;
    while (n < text_size && text[n] != 0) {
        unsigned selector;
        if (selectors == NULL || widths == NULL || text[n] >= selector_size)
            return -1;
        selector = selectors[text[n]];
        if (selector >= width_size) return -1;
        if (selector != 0 && selector != previous) {
            if (texture_lists == NULL || selector >= texture_count) return -1;
            previous = selector;
        }
        ++n;
    }
    if (n == text_size) return -2;
    s = *state;
    for (i = 0; i < n; ++i) {
        uint32_t selector = selectors[text[i]];
        uint32_t width = (uint32_t)widths[selector] << 2;
        if (selector != 0) {
            T64VAlternateTextureRectangle rect;
            if (s.color_pending != 0) {
                emit(&s, sink, context, UINT32_C(0xE7000000), 0);
                emit(&s, sink, context, UINT32_C(0xFA000000), rgba);
                emit(&s, sink, context, UINT32_C(0xE7000000), 0);
                s.color_pending = 0;
            }
            if (s.last_selector != selector) {
                emit(&s, sink, context, UINT32_C(0x06000000), texture_lists[selector]);
                s.last_selector = selector;
            }
            t64v_alternate_texture_rectangle_words(s.x_quarters, width,
                bottom_y & 4095U, top_y & 4095U, &rect);
            emit(&s, sink, context, rect.rectangle_word0, rect.rectangle_word1);
            emit(&s, sink, context, rect.half1_word0, rect.half1_word1);
            emit(&s, sink, context, rect.half2_word0, rect.half2_word1);
        }
        s.x_quarters += width + spacing_quarters;
    }
    *state = s;
    return 0;
}
