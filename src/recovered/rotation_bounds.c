#include "rotation_bounds.h"
#include "shape5.h"

int32_t t64v_rotation_fits_width(const uint8_t shape[25],
                                 int16_t size_flag,int16_t width,
                                 int16_t piece_x,int32_t dx) {
    const uint32_t packed=t64v_shape5_packed_bounds(shape);
    const int32_t low_col=(int32_t)((packed>>8)&255U);
    const int32_t high_col=(int32_t)(packed&255U);
    const int32_t multiplier=size_flag!=0?2:1;
    const int32_t x=(int32_t)piece_x+dx;
    if(x+low_col*multiplier<0) return 0;
    return x+high_col*multiplier+(multiplier-1)<width;
}
