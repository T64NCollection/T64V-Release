#ifndef T64V_TEXT_PREVIEW_H
#define T64V_TEXT_PREVIEW_H
#include "t64v_rom_reader.h"
#include <stddef.h>
#include <stdint.h>
#define T64V_TEXT_PREVIEW_LABELS 6U
#define T64V_TEXT_PREVIEW_LABEL_CAPACITY 64U
typedef struct {
    uint8_t selectors[128];
    uint8_t widths[128];
    uint8_t labels[T64V_TEXT_PREVIEW_LABELS][T64V_TEXT_PREVIEW_LABEL_CAPACITY];
    size_t lengths[T64V_TEXT_PREVIEW_LABELS];
    int ready;
} T64VTextPreview;
/* Only the exact fully verified user-owned ROM. No game strings or glyph
 * assets embedded into the executable. On failure ready=0; previously
 * published arrays/labels remain unmodified. */
int t64v_text_preview_load(T64VRom *rom, T64VTextPreview *out);
/* Developer CPU framebuffer preview: genuine ROM label bytes/width tables
 * and authenticated original atlas glyphs; NOT original GBI rasterization.
 * label 1 = recovered original 'MODE SELECT', 2 = 'TETRIS' (indexes
 * derived from the six source-verified label pointers). Coordinates are
 * Vita preview pixel positions, unlike original quarter-pixel DL units. */
int t64v_text_preview_draw(const T64VTextPreview *preview,
    unsigned label, const uint8_t *glyphs, size_t glyph_bytes,
    uint32_t *framebuffer, size_t framebuffer_pixels,
    unsigned width, unsigned height, unsigned stride,
    int x, int y, uint32_t spacing, uint32_t alignment);
#endif
