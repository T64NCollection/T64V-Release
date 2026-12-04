#include "score_award_commit_m408.h"
#include <limits.h>

/* Convert modulo32 MIPS word into signed 32-bit interpretation
 * without implementation-defined out-of-range uint32->int32 cast.
 */
static int32_t signed32(uint32_t bits) {
    if(bits<=(uint32_t)INT32_MAX)return (int32_t)bits;
    return -(int32_t)(~bits)-1;
}

int t64v_original_score_award_commit_m408(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_mode,
    uint32_t *original_event_word,
    int *notify_requested)
{
    uint32_t target,award,next;
    uint32_t record;
    int notify=0;
    if(board==0 || original_event_word==0 || notify_requested==0)
        return -1;
    /* Genuine original MIPS ADDU modulo-32 source.
     * Signed SLT is applied to the signed 32-bit high-water word
     * and signed newly accumulated target, NOT a guessed score
     * coefficient or unsigned monotonicity.
     */
    target=t64v_read_be32(board+0x2d4U);
    award=t64v_read_be32(board+0x2dcU);
    next=target+award;
    record=t64v_read_be32(board+0x2ccU);
    t64v_write_be32(board+0x2d4U,next);
    /* Original signed MIPS SLT, without C signed overflow. */
    if(signed32(record)<signed32(next)) {
        t64v_write_be32(board+0x2ccU,next);
        if(original_global_mode<2 &&
           t64v_read_be16(board+0x2e4U)!=0) {
            t64v_write_be16(board+0x2e4U,0);
            /* Source JAL 0x80025FF0 notification would execute
             * here, then SW original global event word=0x2000.
             * The external notification callback itself is NOT
             * replicated. Report it so callers cannot silently
             * mistake partial source behavior for full game state.
             */
            notify=1;
            *original_event_word=UINT32_C(0x2000);
        }
    }
    t64v_write_be16(board+0x2e0U,1);
    t64v_write_be16(board+0x33eU,1);
    t64v_write_be16(board+0x342U,3);
    *notify_requested=notify;
    return 1;
}
