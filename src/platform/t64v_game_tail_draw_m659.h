#ifndef T64V_GAME_TAIL_DRAW_M659_H
#define T64V_GAME_TAIL_DRAW_M659_H
#include "t64v_board_stream_m649.h"
typedef struct {
    uint32_t words[2048],word_count,next_cursor;
} T64VGameTailDrawM659;
/* Source suffix 24974..24AD4, including original record labels and
 * mode11 scoreboard text. Score RAM is the owner's decoded save image.
 * No save writes; only bounded output command publication. */
int t64v_game_tail_draw_m659(T64VRom *,const T64VColdGraphicsM623 *,const T64VBoardAssetsM649 *,uint32_t,T64VGameTailDrawM659 *);
#endif
