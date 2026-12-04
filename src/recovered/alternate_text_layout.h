#ifndef T64V_ALTERNATE_TEXT_LAYOUT_H
#define T64V_ALTERNATE_TEXT_LAYOUT_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t measured_advance;
    uint32_t start_x_quarters;
    uint32_t spacing_quarters;
    uint32_t bottom_y_quarters;
    uint32_t top_y_quarters;
    size_t character_count;
} T64VAlternateTextLayout;
/* Original alternate builder 0x8001C630..0x8001C6F4, plus C6FC top-Y.
 * Bounded zero-terminated bytes and caller-owned ROM selector/width tables.
 * Width pass maps input bytes >=128 to selector-table entry zero. This is
 * NOT a claim that the later drawing pass performs the same normalization.
 * measured_advance includes spacing after EVERY character (also the last).
 * Arithmetic wraps uint32; mode uses low two bits as original.
 * 0 success; -1 invalid pointer/table span; -2 missing string terminator.
 * Output unchanged on failure. Empty strings need no tables.
 * Coordinates are original quarter-unit arithmetic, not final Vita pixels. */
int t64v_alternate_text_layout(const uint8_t *text, size_t text_size,
    const uint8_t *selectors, size_t selector_size,
    const uint8_t *widths, size_t width_size,
    uint32_t x, uint32_t y, uint32_t spacing, uint32_t mode,
    T64VAlternateTextLayout *out);
#endif
