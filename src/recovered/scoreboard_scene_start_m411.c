#include "scoreboard_scene_start_m411.h"
#include "board_mode_scene_init.h"
#include <string.h>
static int16_t signed16(const uint8_t *p) {
 uint16_t n=t64v_read_be16(p);
 return (int16_t)(n<32768u?(int32_t)n:(int32_t)n-65536);
}
int t64v_original_scoreboard_scene_start_m411(
 uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
 const uint8_t *scene,size_t scene_bytes,
 const uint8_t *saved_records,size_t saved_bytes) {
 uint8_t next[T64V_MARKED_ROWS_BOARD_BYTES];int16_t current;
 if(!board || !scene || scene_bytes<22u)return -1;
 memcpy(next,board,sizeof(next));current=signed16(scene+20);
 t64v_write_be16(next+0x2e6u,(uint16_t)(current==7?1:(current==9?2:0)));
 if(t64v_original_board_mode_scene_init_fragment(next,sizeof(next),scene,scene_bytes)!=0 ||
    t64v_original_scoreboard_init_m410(next,1,signed16(scene+4),saved_records,saved_bytes)!=0)return -1;
 memcpy(board,next,sizeof(next));return 0;
}
