#ifndef T64V_ORIGINAL_MENU_STYLE_H
#define T64V_ORIGINAL_MENU_STYLE_H
#include "t64v_rom_reader.h"
#include "render_record_color.h"
typedef struct {
    T64VRenderRecordPalette palette;
    int16_t flag12[6], flag14[6];
    int ready;
} T64VOriginalMenuStyle;
typedef struct {
    uint32_t first_label, count;
    uint32_t rgba[5];
} T64VOriginalMenuColors;
/* Load only from authenticated ROM; no embedded palette/flags. Atomic output.
 * Cached style resolves colors without ROM I/O on each frame. */
int t64v_original_menu_style_load(T64VRom *rom, T64VOriginalMenuStyle *out);
/* Sample scene halfword before producer update. Labels use geometry order:
 * fallback0, active1..5. Returns original command RGBA, not final pixels.
 * Output unchanged on failure. Source style/out must not overlap. */
int t64v_original_menu_colors(const T64VOriginalMenuStyle *style,
    uint16_t halfword, int16_t initializer, int16_t parameter,
    T64VOriginalMenuColors *out);
#endif
