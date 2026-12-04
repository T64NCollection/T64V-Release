#include "drop_timing.h"

/* Source original MIPS instructions at 0x80017C08. */
uint16_t t64v_drop_interval_for_mode(int16_t mode, int16_t index,
                                    const uint8_t table16[16],
                                    const uint8_t table31[31])
{
    /* SLTIU sign-extended the LH index, so negative index clamps
     * to the largest table index; do not use a signed comparison.
     */
    const uint32_t unsigned_index=(uint32_t)(int32_t)index;
    const uint32_t lane=(uint32_t)(uint16_t)mode & UINT32_C(3);
    if(lane==0) {
        const uint32_t i=unsigned_index < 16U ? unsigned_index : 15U;
        return table16[i];
    } else {
        const uint32_t i=unsigned_index < 31U ? unsigned_index : 30U;
        return table31[i];
    }
}

/* Source original MIPS instructions at 0x80017C88. */
int32_t t64v_drop_mode_progress(int16_t mode, int16_t progress_base,
                                int16_t index, int32_t raw_progress)
{
    if(mode==0) {
        /* N64 SRA sign-extends, including for negative inputs.
         * C99/C11 on Vita GCC emits the same arithmetic shift.
         */
        return (raw_progress>>2)+(int32_t)progress_base;
    }
    if(mode==1 || mode==3)
        return (raw_progress/10)+(int32_t)progress_base;
    if(mode==2)
        return (int32_t)index;
    return raw_progress;
}

/* Recovered original MIPS VRAM 0x800132B4..0x80013308.
 * Uses a rounded division for a progress/phase value in eighths.
 */
int32_t t64v_drop_phase_eighths(int16_t remaining, int16_t interval) {
    if(remaining<=0) return 0;
    return ((int32_t)remaining * 8 + (interval >> 1)) / interval;
}
