#ifndef T64V_ACTIVE_SLOT_H
#define T64V_ACTIVE_SLOT_H
#include <stdint.h>

/*
 * Behavior recovered from original Japanese Tetris 64 at N64 VRAM
 * 0x800129B0..0x800129F0. Origin +0x312 is the index used as starting
 * point; on a matching different slot, origin +0x302 and +0x306 are set.
 * The original callsite passes a four-bit mask from another game struct.
 *
 * This is a four-slot selection primitive. Gameplay purpose (opponent
 * target / turn control / something else) remains provisional.
 *
 * Returns original MIPS v0: 2,3,4 for a match after 1,2,3 tries,
 * or 4 with *no writes* if no other slot is active.
 */
int32_t t64v_find_other_active_slot(int16_t current_slot,
                                    uint16_t active_mask,
                                    int16_t *slot_at_302,
                                    int16_t *slot_at_306);

#endif
