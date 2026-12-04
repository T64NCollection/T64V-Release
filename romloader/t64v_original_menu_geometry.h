#ifndef T64V_ORIGINAL_MENU_GEOMETRY_H
#define T64V_ORIGINAL_MENU_GEOMETRY_H
#include "t64v_rom_reader.h"
#include "t64v_text_preview.h"
#include "alternate_text_layout.h"
#include <stdint.h>
#define T64V_ORIGINAL_MENU_RECORDS 6U
typedef struct {
    uint32_t source_string_pc;
    int16_t center_x;
    int16_t original_y;
    unsigned spacing;
    unsigned alignment;
    T64VAlternateTextLayout text_layout;
} T64VOriginalMenuTextPlacement;
typedef struct {
    T64VOriginalMenuTextPlacement labels[T64V_ORIGINAL_MENU_RECORDS];
} T64VOriginalMenuGeometry;
/* Recover the six source menu text locations from the authenticated ROM's
 * two scene4 16-byte record lists, and compute each string's exact original
 * native alignment via the recovered 0x8001C630 MIPS layout helper.
 * Only handles the original record wrapper's width-auto mode (field8
 * bits 16..23 zero). Does not emulate scene color/selection/other geometry.
 * Output remains unchanged on failure; no ROM data included in the app. */
int t64v_original_menu_geometry_load(T64VRom *rom,
    const T64VTextPreview *preview,T64VOriginalMenuGeometry *out);
#endif
