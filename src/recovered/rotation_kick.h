#ifndef T64V_ROTATION_KICK_H
#define T64V_ROTATION_KICK_H
#include <stdint.h>

/*
 * Reconstructed original N64 routines 0x80016328..0x80016430 and
 * 0x80016434..0x8001653C.
 *
 * ORIGINAL original-vram 0x80016328: probe complete grid collision
 * 0x80015CE0 with selected shape. VRAM 0x80016434: probe original
 * horizontal-only boundary fit 0x80015F0C. Both implement the exact
 * same kick search order; only the predicate differs.
 *
 * a0 is board pointer, a1 is candidate orientation selector,
 * a2 pointer to a signed 32-bit kick value. Kick is overwritten
 * ONLY on a successful probe (original otherwise leaves it unchanged).
 * Returns 1 for found legal offset, 0 if no candidate succeeds.
 */
typedef struct {
    int16_t doubled_size;    /* original board+0x34A */
    uint8_t allow_kicks;     /* original board+0x2C9 */
} T64VRotationKickSettings;

typedef int32_t (*T64VRotationKickPredicate)(
    void *context, int32_t candidate_selector, int32_t offset_x,
    int32_t offset_y
);

int32_t t64v_find_rotation_kick(const T64VRotationKickSettings *settings,
                                int32_t candidate_selector,
                                T64VRotationKickPredicate place_check,
                                void *context,
                                int32_t *chosen_offset);
#endif
