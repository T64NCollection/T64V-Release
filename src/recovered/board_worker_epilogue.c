#include "board_worker_epilogue.h"
#include "mode_progress.h"

/* Original N64 MIPS SUBU/ADDU signed *tests* apply to a
 * modulo-32-bit subtraction. Never invoke undefined C
 * signed-overflow in native source arithmetic.
 */
static int32_t source_sub32(int32_t a,int32_t b) {
    return (int32_t)((uint32_t)a-(uint32_t)b);
}
static int32_t source_add32(int32_t a,int32_t b) {
    return (int32_t)((uint32_t)a+(uint32_t)b);
}
static int16_t source_sh16(int32_t a) {
    return (int16_t)(uint16_t)(uint32_t)a;
}
static int32_t source_score_step(int32_t difference) {
    /* Original N64 MIPS signed threshold branch chain
     * at 0x80012FEC..0x800130B4. Difference is positive.
     */
    if(difference>=100000001) return 100000000;
    if(difference>=10000001) return 10000000;
    if(difference>=1000001) return 1000000;
    if(difference>=100001) return 100000;
    if(difference>=10001) return 10000;
    if(difference>=1001) return 1000;
    if(difference>=101) return 100;
    if(difference>=11) return 10;
    return 1;
}

int t64v_original_board_worker_epilogue(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *global_event,
    int16_t original_rom_mode_threshold,
    uint8_t original_bio_valid,
    int16_t original_bio_value) {
    int32_t value;
    if(!board || !global_event)return -1;

    /* Original signed state+0x2E2 gate, score target and
     * separately enabled score display+0x2E0.
     */
    if(t64v_read_be16(board+0x2E2U)!=0) {
        int32_t target=(int32_t)t64v_read_be32(board+0x2D4U);
        if(target>=1000000000) {
            target=999999999;
            t64v_write_be32(board+0x2D4U,(uint32_t)target);
        }
        if(t64v_read_be16(board+0x2E0U)!=0) {
            int32_t display=(int32_t)t64v_read_be32(board+0x2D8U);
            const int32_t difference=source_sub32(target,display);
            if(difference>0) {
                display=source_add32(display,source_score_step(difference));
                t64v_write_be32(board+0x2D8U,(uint32_t)display);
            }
            t64v_write_be16(board+0x2E0U,
                (int16_t)(display<target));
        }
    }
    /* Source +0x2D0 holds signed high-water score of the
     * DISPLAY, not necessarily current target +0x2D4.
     */
    {
        const int32_t displayed=(int32_t)t64v_read_be32(board+0x2D8U);
        const int32_t maximum=(int32_t)t64v_read_be32(board+0x2D0U);
        if(maximum<displayed)
            t64v_write_be32(board+0x2D0U,(uint32_t)displayed);
    }

    /* Original independently enabled source progression
     * timer at +0x334, target +0x338, current +0x33A.
     */
    if(t64v_read_be16(board+0x334U)!=0) {
        if(t64v_read_be16(board+0x338U)>=10000)
            t64v_write_be16(board+0x338U,9999);
        if(t64v_read_be16(board+0x33EU)!=0) {
            int32_t timer=t64v_read_be16(board+0x342U);
            timer=(int32_t)source_sh16(timer-1);
            t64v_write_be16(board+0x342U,source_sh16(timer));
            if(timer<=0) {
                int32_t current=t64v_read_be16(board+0x33AU);
                int32_t target=t64v_read_be16(board+0x338U);
                int32_t progress;
                if(current<target) {
                    current=(int32_t)source_sh16(current+1);
                    t64v_write_be16(board+0x33AU,source_sh16(current));
                }
                t64v_write_be16(board+0x342U,3);
                progress=t64v_original_mode_progress(board,current);
                if(t64v_read_be16(board+0x330U)<progress) {
                    t64v_write_be16(board+0x330U,source_sh16(progress));
                    *global_event|=UINT32_C(0x80);
                }
            }
            t64v_write_be16(board+0x33EU,
                (int16_t)(t64v_read_be16(board+0x33AU)<
                          t64v_read_be16(board+0x338U)));
        }
    }

    /* Original raw board mode+0x2E6==2 separate timed
     * progression against owner-ROM source table entry
     * 0x80045A20 + 2*(signed board+0x2F6).
     */
    if(t64v_read_be16(board+0x2E6U)==2) {
        value=(int32_t)source_sh16(t64v_read_be16(board+0x2FCU)-1);
        t64v_write_be16(board+0x2FCU,source_sh16(value));
        if(value<=0) {
            int32_t ticks,base,progress;
            t64v_write_be16(board+0x2FCU,2);
            ticks=(int32_t)source_sh16(t64v_read_be16(board+0x2FAU)+1);
            t64v_write_be16(board+0x2FAU,source_sh16(ticks));
            if(ticks>=original_rom_mode_threshold) {
                /* Source runtime Bio-record flag selects signed
                 * original value +0x24 or fallback 80.
                 */
                base=original_bio_valid?original_bio_value:80;
                progress=base-20;
                if(progress<0)progress=0;
                if(progress>100)progress=100;
                t64v_write_be16(board+0x2F6U,
                                source_sh16(progress/20));
                t64v_write_be16(board+0x2FAU,0);
            }
        }
    }

    /* Original extra +0x30A / +0x30C animation/
     * tick counter branch, independent of raw mode.
     */
    if(t64v_read_be16(board+0x30AU)!=0) {
        value=(int32_t)source_sh16(t64v_read_be16(board+0x30CU)-1);
        t64v_write_be16(board+0x30CU,source_sh16(value));
        if(value<=0) {
            int32_t current=t64v_read_be16(board+0x30AU);
            t64v_write_be16(board+0x30CU,3);
            if(current<27)
                t64v_write_be16(board+0x30AU,source_sh16(current+1));
        }
    }
    return 0;
}
