#ifndef T64V_BOARD_DRAW_HIGHLIGHT_M632_H
#define T64V_BOARD_DRAW_HIGHLIGHT_M632_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t words[14],word_count,next_cursor,highlight;
    int32_t left,top,right,bottom;
} T64VBoardHighlightM632;
/* Original board renderer 19C74..19DC0. Uses original ROM shape lookup
 * (including display selector, not physics rotation) and occupied bounds.
 * Emits active-column highlight only under original scene/board gates. */
int t64v_board_draw_highlight_m632(T64VRom *,const uint8_t *,size_t,const uint8_t *,size_t,uint32_t,T64VBoardHighlightM632 *);
#endif
