#include "shape5.h"

uint32_t t64v_shape5_column_occupied(const uint8_t shape[25], uint32_t col) {
    unsigned y;
    for(y=0;y<5;y++) {
        if(shape[y*5+col]!=0) return 1;
    }
    return 0;
}

uint32_t t64v_shape5_row_occupied(const uint8_t shape[25], uint32_t row) {
    unsigned x;
    for(x=0;x<5;x++) {
        if(shape[row*5+x]!=0) return 1;
    }
    return 0;
}

uint32_t t64v_shape5_packed_bounds(const uint8_t shape[25]) {
    uint32_t top=0, bottom=4, left=0, right=4;
    while(!t64v_shape5_row_occupied(shape,top)) top++;
    while(!t64v_shape5_row_occupied(shape,bottom)) bottom--;
    while(!t64v_shape5_column_occupied(shape,left)) left++;
    while(!t64v_shape5_column_occupied(shape,right)) right--;
    return (top<<24)|(bottom<<16)|(left<<8)|right;
}
