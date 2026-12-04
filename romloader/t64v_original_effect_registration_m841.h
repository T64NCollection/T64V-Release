#ifndef T64V_ORIGINAL_EFFECT_REGISTRATION_M841_H
#define T64V_ORIGINAL_EFFECT_REGISTRATION_M841_H

#include "t64v_music_bank.h"

enum { T64V_ORIGINAL_EFFECT_HANDLES_M841 = 82,
       T64V_ORIGINAL_EFFECT_DISTINCT_WAVES_M841 = 15 };

typedef struct {
    unsigned registered;
    unsigned distinct_waves;
    /* Source sound-record 0..81 -> native bank sound ordinal. The original
     * fresh player returns these same numbers as N64 handles, but only
     * while all 82 original player slots start unoccupied. */
    uint8_t sound_ordinal[T64V_ORIGINAL_EFFECT_HANDLES_M841];
    int16_t original_initial_handle[T64V_ORIGINAL_EFFECT_HANDLES_M841];
} T64VOriginalEffectRegistrationM841;

/* SOURCE-STARTUP-ONLY mapping, not a live N64 audio player or PCM emitter.
 * Requires a bank read from a fully authenticated owner ROM using
 * t64v_rom_music_bank_read(), the original player capacity 82 and the
 * caller's independently established freshly empty player slots.
 * Validates all original B1 effects bank sound records before publishing
 * the ordinal==initial-handle source mapping. No voice slots are changed,
 * no asset bytes are copied, and no disk I/O or sound playback is done.
 *
 * Re-registering into nonempty slots, unequal capacities or a different
 * bank is deliberately unsupported. The original AddSound searches the
 * first vacant slot, and can return -1; it is NOT always ordinal==handle.
 * Return 0 for success, negative on invalid/bank errors; *out is
 * transactional, with disjoint source/control/output regions required. */
int t64v_original_effect_registration_m841(
    const T64VMusicBank *bank,
    unsigned original_player_capacity,
    unsigned fresh_empty_player,
    T64VOriginalEffectRegistrationM841 *out);

#endif
