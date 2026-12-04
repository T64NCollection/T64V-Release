#ifndef T64V_EFFECT_EVENT_MAP_M839_H
#define T64V_EFFECT_EVENT_MAP_M839_H

#include "t64v_rom_reader.h"

enum { T64V_EFFECT_EVENT_CHANNELS_M839 = 15,
       T64V_EFFECT_EVENT_RECORDS_M839 = 82,
       T64V_EFFECT_EVENT_MAX_REQUESTS_M839 = 16 };

/* Original source event producer channels, not named game actions. The
 * authenticated ROM B1 sound-record groups span 82 candidate records in
 * this same order. Do not claim record-to-live-handle parity until the
 * original audio object's IDs and bank registration are connected. */
typedef struct {
    uint8_t bases[T64V_EFFECT_EVENT_CHANNELS_M839];
    uint8_t moduli[T64V_EFFECT_EVENT_CHANNELS_M839];
    uint32_t gain_bits[T64V_EFFECT_EVENT_CHANNELS_M839];
} T64VEffectEventTableM839;

typedef struct {
    uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839];
    uint8_t record_slots[T64V_EFFECT_EVENT_MAX_REQUESTS_M839];
    uint32_t gain_bits[T64V_EFFECT_EVENT_MAX_REQUESTS_M839];
    unsigned record_count;
    uint32_t emitted_event_mask;
} T64VEffectEventPlanM839;

/* Read original event groups at VRAM 0x8004B970/80/90 from a fully
 * authenticated ROM; verify they partition the 82 record slots exactly.
 * Transactional: failure leaves *out unchanged. No ROM data embedded. */
int t64v_rom_effect_event_table_m839(T64VRom *rom,
                                     T64VEffectEventTableM839 *out);

/* Preview source-equivalent event-group request slots and counter changes.
 * Source bit 13 requests TWO consecutive slots or none when the second is
 * outside signed live limit; it can still advance one counter on failure.
 * Ignore requests when disabled. Refuse malformed tables/counters or bits
 * outside source channels, without modifying inputs or *out. This does not
 * queue PCM, mutate source records, or assign human-facing cue names. */
int t64v_effect_event_plan_m839(const T64VEffectEventTableM839 *table,
                                const uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839],
                                int16_t limit, uint32_t event_mask,
                                unsigned disabled, T64VEffectEventPlanM839 *out);

#endif
