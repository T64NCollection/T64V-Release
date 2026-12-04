#include "spawn_position.h"
#include "shape5.h"
#include <stdint.h>

static int16_t trunc16(int32_t n) {
    return (int16_t)(uint16_t)(uint32_t)n;
}

void t64v_spawn_position(T64VSpawnPosition *s,
                         const uint8_t shape[25],int32_t which) {
    const uint32_t bounds=t64v_shape5_packed_bounds(shape);
    const int32_t min_column=(int32_t)((bounds>>8)&255U);
    const int32_t max_column=(int32_t)(bounds&255U);
    const int32_t max_row=(int32_t)((bounds>>16)&255U);
    const int32_t scale=(which&1)?(s->preview_size!=0?2:1)
                                   :(s->active_size!=0?2:1);
    const int32_t left=min_column*scale;
    const int32_t right=(max_column+1)*scale;
    const int32_t extent=(right-left+1)/2; /* MIPS SRA of positive */
    const int32_t spawn_x=((int32_t)s->board_width>>1)-extent-left;
    const int32_t bottom=(max_row+1)*scale;
    const int32_t spawn_y=(s->special_height?9:10)-bottom;
    if(which&1) {
        s->preview_x=trunc16(spawn_x);
        s->preview_y=trunc16(spawn_y);
    } else if(which==0) {
        s->active_x=trunc16(spawn_x);
        s->active_y=trunc16(spawn_y);
    } else {
        s->active_y=trunc16(spawn_y);
    }
}
