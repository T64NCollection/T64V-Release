#include "alternate_text_layout.h"
#include "alternate_rectangle_mode.h"
int t64v_alternate_text_layout(const uint8_t *text, size_t text_size,
    const uint8_t *selectors, size_t selector_size,
    const uint8_t *widths, size_t width_size,
    uint32_t x, uint32_t y, uint32_t spacing, uint32_t mode,
    T64VAlternateTextLayout *out)
{
    size_t count = 0;
    uint32_t advance = 0;
    T64VAlternateRectangleMode aligned;
    T64VAlternateTextLayout result;
    if (text == NULL || out == NULL) return -1;
    while (count < text_size && text[count] != 0) {
        unsigned code = text[count] < 128U ? text[count] : 0U;
        unsigned selector;
        if (selectors == NULL || widths == NULL || code >= selector_size)
            return -1;
        selector = selectors[code];
        if (selector >= width_size) return -1;
        advance += (uint32_t)widths[selector] + spacing;
        ++count;
    }
    if (count == text_size) return -2;
    t64v_alternate_rectangle_mode(x, advance, spacing, y, mode, &aligned);
    result.measured_advance = advance;
    result.start_x_quarters = aligned.s1_scaled;
    result.spacing_quarters = aligned.t7_scaled;
    result.bottom_y_quarters = aligned.t8_width_plus_64;
    result.top_y_quarters = (y << 2) + 12U;
    result.character_count = count;
    *out = result;
    return 0;
}
