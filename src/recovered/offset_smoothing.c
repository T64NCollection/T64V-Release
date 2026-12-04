#include "offset_smoothing.h"
#include <stdint.h>

static int16_t narrow32(int32_t v) {
    /* MIPS SH discards high 16 bits. */
    return (int16_t)(uint16_t)(uint32_t)v;
}

void t64v_offset_smooth(int16_t *pending_delta,
                            int16_t *smoothed_position) {
    int32_t outstanding=*pending_delta;
    int32_t step;
    if(outstanding==0) return;
    if(outstanding>=3)step=2;
    else if(outstanding < -2)step=-2;
    else step=outstanding;
    *pending_delta=narrow32(outstanding-step);
    *smoothed_position=narrow32((int32_t)*smoothed_position+step);
}
