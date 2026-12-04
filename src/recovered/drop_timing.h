#ifndef T64V_DROP_TIMING_H
#define T64V_DROP_TIMING_H
#include <stdint.h>

/*
 * Original Tetris 64, VRAM 0x80017C08..0x80017C84:
 * compute a mode-sensitive interval from the ROM's two timing tables.
 * Input is board+0x2E8 (mode) and board+0x32E (index).
 * Output is board+0x326 (interval), used in divisions in original
 * game code at 0x800132B4 and 0x8001A31C.
 *
 * Tables MUST be read from the verified owner-supplied ROM, not bundled.
 * Tables reside at 0x800459C8 (16 bytes) and 0x800459D8 (31 bytes).
 */
uint16_t t64v_drop_interval_for_mode(int16_t mode, int16_t index,
                                    const uint8_t table16[16],
                                    const uint8_t table31[31]);

/*
 * Original Tetris 64, VRAM 0x80017C88..0x80017CE8:
 * return board-mode dependent progress, given the existing
 * board+0x332 field and board+0x32E field and caller's a1.
 * This does not mutate board fields.
 */
int32_t t64v_drop_mode_progress(int16_t mode, int16_t progress_base,
                                int16_t index, int32_t raw_progress);

/* Original game board helper VRAM 0x800132B4:
 * board+0x35E is a positive remaining-step counter,
 * board+0x326 is the positive interval from t64v_drop_interval_for_mode.
 * Returns original integer phase calculation with half-interval rounding.
 * Precondition: interval != 0; original MIPS BREAKs on zero.
 */
int32_t t64v_drop_phase_eighths(int16_t remaining, int16_t interval);
#endif
