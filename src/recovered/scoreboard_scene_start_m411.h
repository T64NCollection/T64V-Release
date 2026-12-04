#ifndef T64V_SCOREBOARD_SCENE_START_M411_H
#define T64V_SCOREBOARD_SCENE_START_M411_H
#include "scoreboard_init_m410.h"
/* Original active-board branch 80012B48..80012B8C with nested scoreboard
 * 800155A0..80015620, stopping before progression at80012B90.
 * Caller has already passed original active-board mask gate.
 * Scene bytes include signed global mode+4, raw mode+6, current scene+20.
 * Category: scene7 ->1, scene9 ->2, all other indices ->0.
 * Original board flag+2E4=1, fresh scoreboard flag=1. Saved records are
 * caller-owned mutable RAM, not cartridge constants or invented defaults.
 * On invalid inputs/bounds preserve entire board. No output/input aliasing.
 */
int t64v_original_scoreboard_scene_start_m411(
 uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
 const uint8_t *scene,size_t scene_bytes,
 const uint8_t *saved_records,size_t saved_bytes);
#endif
