#ifndef T64V_RENDER_RECORD_COLOR_H
#define T64V_RENDER_RECORD_COLOR_H
#include <stdint.h>

/* Caller supplies colors resolved from its user ROM. No palette is embedded. */
typedef struct {
    uint32_t override_rgba;
    uint32_t alternate_rgba;
    uint32_t selected_rgba;
    uint32_t normal_rgba;
} T64VRenderRecordPalette;

/* Original 0x80022354..0x800223EC. palette must be non-NULL.
 * Nonzero flag14 takes priority and bypasses ALL alpha scaling.
 * Otherwise flag12 selects alternate color before index selection.
 * selected_index compares its 32-bit representation with record_index.
 * This returns command RGBA; it does not emit commands or composite pixels. */
uint32_t t64v_original_render_record_color(
    int16_t flag12, int16_t flag14, uint32_t record_index,
    int32_t selected_index, uint8_t factor, uint32_t selection_mask,
    const T64VRenderRecordPalette *palette);
#endif
