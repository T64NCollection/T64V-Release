#include "board_state6_predicate.h"

int32_t t64v_original_state6_predicate(
    const uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_state) {
    const int32_t width=t64v_read_be16(board+0x374U);
    int32_t i;
    if(original_global_state!=3 || width<=0)
        return 0;
    if((uint32_t)width>T64V_MARKED_ROWS_BOARD_BYTES-0x42CU)
        return -1; /* Prevent original unchecked pointer overrun. */
    for(i=0;i<width;i++)
        if(board[0x42CU+(uint32_t)i]!=0)
            return 1;
    return 0;
}
