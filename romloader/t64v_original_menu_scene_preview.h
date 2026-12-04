#ifndef T64V_ORIGINAL_MENU_SCENE_PREVIEW_H
#define T64V_ORIGINAL_MENU_SCENE_PREVIEW_H
#include "t64v_text_preview.h"
#include "t64v_atlas_preview.h"
#include "t64v_original_menu_geometry.h"
#include "t64v_original_menu_style.h"
#include <stddef.h>
#include <stdint.h>
#define T64V_ORIGINAL_MENU_W 320U
#define T64V_ORIGINAL_MENU_H 240U
#define T64V_ORIGINAL_MENU_PIXELS (T64V_ORIGINAL_MENU_W*T64V_ORIGINAL_MENU_H)
/* Developer-only source-record original-coordinate CPU preview.
 * All original text, glyph, coordinate and primitive-color inputs are
 * loaded from authenticated owner ROM by separate APIs. Original GPU
 * blend/coverage/backdrop/filter is NOT reproduced: texel RGB is point-
 * sampled and multiplied by source primitive RGB; nonzero alpha is opaque.
 * Caller provides two distinct >=76800-pixel buffers; scratch output may
 * change even on failure, but public framebuffer/out_count remain unchanged.
 * No stack arrays, persistent allocations, ROM I/O or embedded game assets. */
int t64v_original_menu_scene_preview_draw(
    const T64VTextPreview *texts,const T64VAtlasPreview *atlas,
    const T64VOriginalMenuGeometry *geometry,
    const T64VOriginalMenuStyle *style,
    uint16_t scene_halfword,int16_t initializer,int16_t parameter,
    uint32_t background,
    uint32_t *scratch,size_t scratch_pixels,
    uint32_t *framebuffer,size_t framebuffer_pixels,
    unsigned *out_scene_labels);
#endif
