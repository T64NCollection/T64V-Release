#ifndef T64V_UI_FONT_M1006_H
#define T64V_UI_FONT_M1006_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "../../romloader/t64v_board_buffers_internal.h"

/* Pack the already-authenticated original forty 16x16 RGBA glyphs into
 * one linear Vita texture. Row padding is retained; invalid spans and
 * overlap are rejected before any writes. No game assets are embedded. */
static inline int t64v_ui_font_pack_m1006(const uint8_t *tiles,size_t tile_bytes,
    uint8_t *destination,size_t stride,size_t capacity)
{
    enum {GLYPHS=40, WIDTH=640, HEIGHT=16, TILE_BYTES=1024};
    if(!tiles||!destination||tile_bytes<GLYPHS*TILE_BYTES||stride<WIDTH*4U||
       (stride&3U)||stride>SIZE_MAX/HEIGHT||capacity<stride*HEIGHT)return -1;
    const T64VBoardBuffer regions[]={{tiles,GLYPHS*TILE_BYTES},{destination,stride*HEIGHT}};
    if(!t64v_board_buffers_disjoint(regions,2))return -1;
    for(unsigned g=0;g<GLYPHS;g++)
        for(unsigned y=0;y<HEIGHT;y++)
            memcpy(destination+stride*y+g*64U,tiles+g*TILE_BYTES+y*64U,64U);
    return 0;
}
#endif
