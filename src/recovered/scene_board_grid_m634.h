#ifndef T64V_SCENE_BOARD_GRID_M634_H
#define T64V_SCENE_BOARD_GRID_M634_H
#include "scene_rect_clip_m633.h"
#define T64V_GRID_WORDS_M634 (640U*10U+2U)
typedef struct {
    uint32_t normal[16],alternate[16];
} T64VGridListsM634;
typedef struct {
    uint32_t words[T64V_GRID_WORDS_M634],word_count,next_cursor,last_list,last_setup,stop_pc;
    uint32_t cells,rectangles;
} T64VGridDrawM634;
/* Original 19F74..1A20C, including the pause/scene suppression branch.
 * Caller supplies original runtime texture-list table, not host pointers.
 * Board and scene are the decoded original records. */
int t64v_board_grid_m634(const uint8_t *,size_t,const uint8_t *,size_t,const T64VGridListsM634 *,uint32_t,T64VGridDrawM634 *);
/* Disposable grid record: contents are unspecified after a failed call. */
int t64v_board_grid_scratch_m666(const uint8_t *,size_t,const uint8_t *,size_t,const T64VGridListsM634 *,uint32_t,T64VGridDrawM634 *);
#endif
