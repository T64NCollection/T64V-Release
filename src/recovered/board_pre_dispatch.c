#include "board_pre_dispatch.h"
#include "board_state_latch.h"

/* N64 MIPS board+0x318 state and history always latch even when
 * original board+0x32A nonzero gates the counter adjustment.
 */
int16_t t64v_original_board_pre_dispatch(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_mode,uint32_t *global_event_word) {
    int32_t left,right;
    const uint32_t mode=(uint16_t)original_global_mode&3U;

    t64v_original_board_state_latch(board);

    /* Original MIPS 0x800133A8..0x80013424:
     * Reconcile only when all original source gates pass:
     * lbu board+0x32A ==0; signed +0x324 !=0;
     * signed NEW active state +0x318 !=8;
     * flags halfword+0x322 bit0x4 set; signed +0x304 !=0
     * AND signed +0x300 !=0.
     */
    if(board[0x32AU]==0 &&
       t64v_read_be16(board+0x324U)!=0 &&
       t64v_read_be16(board+0x318U)!=8 &&
       (((uint16_t)t64v_read_be16(board+0x322U))&4U)!=0U &&
       (right=t64v_read_be16(board+0x304U))!=0 &&
       (left=t64v_read_be16(board+0x300U))!=0) {
        /* Original signed SLT v1,v0; original SUBU result
         * fits int32 since both operands came from signed LH.
         */
        if(left<right) {
            t64v_write_be16(board+0x304U,(int16_t)(uint16_t)(right-left));
            t64v_write_be16(board+0x300U,0);
        } else {
            t64v_write_be16(board+0x300U,(int16_t)(uint16_t)(left-right));
            t64v_write_be16(board+0x304U,0);
        }
        *global_event_word|=UINT32_C(0x40);
    }

    /* Original N64 0x80013428..0x80013488:
     * only the LOW TWO BITS of signed original global mode
     * determine which bits are cleared, regardless of sign.
     * 1 removes low SIX bits; 3 removes low ONE bit.
     */
    if(mode==1U) {
        t64v_write_be16(board+0x320U,
          (int16_t)(uint16_t)((uint16_t)t64v_read_be16(board+0x320U)&
                              UINT16_C(0xFFC0)));
        t64v_write_be16(board+0x322U,
          (int16_t)(uint16_t)((uint16_t)t64v_read_be16(board+0x322U)&
                              UINT16_C(0xFFC0)));
    } else if(mode==3U) {
        t64v_write_be16(board+0x320U,
          (int16_t)(uint16_t)((uint16_t)t64v_read_be16(board+0x320U)&
                              UINT16_C(0xFFFE)));
        t64v_write_be16(board+0x322U,
          (int16_t)(uint16_t)((uint16_t)t64v_read_be16(board+0x322U)&
                              UINT16_C(0xFFFE)));
    }
    return t64v_read_be16(board+0x318U);
}
