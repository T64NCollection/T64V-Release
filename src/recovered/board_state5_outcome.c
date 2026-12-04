#include "board_state5_outcome.h"

int16_t t64v_original_state5_after_step(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    T64VOriginalState5Effect effect,void *opaque) {
    int32_t counter=t64v_read_be16(board+0x2F4U);
    /* Source N64 0x800138F0 BEQZL: when counter zero
     * the decrement executes in its TAKEN delay slot;
     * when nonzero original external JAL is invoked with
     * a1=1, then the counter is loaded again before
     * the decrement. No callback when original zero.
     */
    if(counter!=0) {
        /* The original effect is REQUIRED on this branch.
         * Reject missing native dependency rather than
         * silently choosing invented gameplay behavior.
         */
        if(!effect)return INT16_MIN;
        effect(opaque,board,1);
        counter=t64v_read_be16(board+0x2F4U);
    }
    t64v_write_be16(board+0x2F4U,(int16_t)(uint16_t)(counter-1));
    counter=t64v_read_be16(board+0x2F4U);
    if(counter<=0)t64v_write_be16(board+0x31AU,6);
    return t64v_read_be16(board+0x31AU);
}
