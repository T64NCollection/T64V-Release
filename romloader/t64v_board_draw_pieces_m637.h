#ifndef T64V_BOARD_DRAW_PIECES_M637_H
#define T64V_BOARD_DRAW_PIECES_M637_H
#include "t64v_rom_reader.h"
#include "../src/recovered/scene_piece_draw_m635.h"
typedef struct {
    uint32_t words[308],word_count,next_cursor,last_setup;
    int32_t active_x,active_y,preview_x,preview_y,fall_offset;
    uint32_t preview_cells,active_cells;
} T64VBoardPiecesM637;
/* Original 1A20C..1A420. Explicit worker texture table (44 words).
 * Caller provides cached texture/setup identifiers from M634. */
int t64v_board_draw_pieces_m637(T64VRom *,const uint8_t *,size_t,const uint32_t [44],uint32_t,uint32_t,uint32_t,T64VBoardPiecesM637 *);
#endif
