#ifndef T64V_BOARD_DRAW_PREFIX_M631_H
#define T64V_BOARD_DRAW_PREFIX_M631_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t words[32],word_count,next_cursor,stop_pc;
    int16_t left,top,right,bottom;
} T64VBoardDrawPrefixM631;
/* Original 19A58..19C74 (inactive branch stops at 1BDFC).
 * Exact source prefix only, not the full board renderer. */
int t64v_board_draw_prefix_m631(T64VRom *,const uint8_t *,size_t,const uint8_t *,size_t,uint32_t,T64VBoardDrawPrefixM631 *);
#endif
