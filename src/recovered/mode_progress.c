#include "mode_progress.h"
#include <stdint.h>

static int32_t arithmetic_shift_right_2(int32_t v) {
    /* MIPS SRA rounds negative results toward minus infinity.
     * C shift of negative signed is implementation-defined, so
     * use mathematically equivalent division without -INT_MIN.
     */
    int64_t value=v;
    if(value>=0)return (int32_t)(value/4);
    return (int32_t)(-((-value+3)/4));
}
int32_t t64v_original_mode_progress(
    const uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t accumulator) {
    const int32_t mode=t64v_read_be16(board+0x2E8);
    const int32_t base=t64v_read_be16(board+0x332);
    if(mode==0)
        return (int32_t)((uint32_t)arithmetic_shift_right_2(accumulator)
                         +(uint32_t)base);
    if(mode==1||mode==3)
        return (int32_t)((uint32_t)(accumulator/10)+(uint32_t)base);
    if(mode==2)return t64v_read_be16(board+0x32E);
    return accumulator;
}
