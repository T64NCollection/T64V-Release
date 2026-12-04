#ifndef T64V_RENDER_RECORD_ALPHA_H
#define T64V_RENDER_RECORD_ALPHA_H
#include <stdint.h>

/* Original0x80022394..0x800223EC, ONLY the scaling path reached when
 * record+14 is zero. Colors are runtime inputs, never embedded palette data.
 * factor is the byte supplied by the source scene render request.
 * MIPS SLLV uses the low five index bits. Unselected records attenuate
 * rounded alpha by (alpha+1)/3. RGB bytes remain unchanged.
 * This is command-color arithmetic, not pixel compositing. */
uint32_t t64v_original_render_record_alpha(
    uint32_t rgba, uint8_t factor,
    uint32_t selection_mask, uint32_t record_index);
#endif
