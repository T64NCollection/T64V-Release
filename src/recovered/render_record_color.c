#include "render_record_color.h"
#include "render_record_alpha.h"

uint32_t t64v_original_render_record_color(
    int16_t flag12, int16_t flag14, uint32_t record_index,
    int32_t selected_index, uint8_t factor, uint32_t selection_mask,
    const T64VRenderRecordPalette *palette)
{
    uint32_t rgba;
    if (flag14 != 0) return palette->override_rgba;
    if (flag12 != 0) rgba = palette->alternate_rgba;
    else if (record_index == (uint32_t)selected_index)
        rgba = palette->selected_rgba;
    else rgba = palette->normal_rgba;
    return t64v_original_render_record_alpha(
        rgba, factor, selection_mask, record_index);
}
