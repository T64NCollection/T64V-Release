#include "t64v_effect_event_map_m839.h"
#include "t64v_board_buffers_internal.h"
#include <string.h>

enum {
    EVENT_ROM_MODULI_M839 = 0x4c570U,
    EVENT_ROM_BASES_M839 = 0x4c580U,
    EVENT_ROM_GAINS_M839 = 0x4c590U,
};

static int table_valid(const T64VEffectEventTableM839 *table)
{
    unsigned next = 0;
    for (unsigned i = 0; i < T64V_EFFECT_EVENT_CHANNELS_M839; ++i) {
        if (!table->moduli[i] || table->bases[i] != next ||
            table->moduli[i] > T64V_EFFECT_EVENT_RECORDS_M839 - next)
            return 0;
        next += table->moduli[i];
    }
    return next == T64V_EFFECT_EVENT_RECORDS_M839;
}

int t64v_rom_effect_event_table_m839(T64VRom *rom,
                                     T64VEffectEventTableM839 *out)
{
    if (!rom || !out)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {rom, sizeof *rom}, {rom->cache, rom->cache_size}, {out, sizeof *out},
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof regions / sizeof regions[0]))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    T64VEffectEventTableM839 next = {0};
    uint8_t gains[4 * T64V_EFFECT_EVENT_CHANNELS_M839];
    int rc = t64v_rom_read(rom, EVENT_ROM_MODULI_M839, next.moduli, sizeof next.moduli);
    if (rc) return rc;
    rc = t64v_rom_read(rom, EVENT_ROM_BASES_M839, next.bases, sizeof next.bases);
    if (rc) return rc;
    rc = t64v_rom_read(rom, EVENT_ROM_GAINS_M839, gains, sizeof gains);
    if (rc) return rc;
    for (unsigned i = 0; i < T64V_EFFECT_EVENT_CHANNELS_M839; ++i)
        next.gain_bits[i] = ((uint32_t)gains[4U * i] << 24) |
                            ((uint32_t)gains[4U * i + 1] << 16) |
                            ((uint32_t)gains[4U * i + 2] << 8) |
                             (uint32_t)gains[4U * i + 3];
    if (!table_valid(&next))
        return T64V_ROM_ERR_FORMAT;
    *out = next;
    return T64V_ROM_OK;
}

int t64v_effect_event_plan_m839(const T64VEffectEventTableM839 *table,
                                const uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839],
                                int16_t limit, uint32_t event_mask,
                                unsigned disabled, T64VEffectEventPlanM839 *out)
{
    if (!table || !counters || !out)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {table, sizeof *table}, {counters, T64V_EFFECT_EVENT_CHANNELS_M839},
        {out, sizeof *out},
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof regions / sizeof regions[0]) ||
        !table_valid(table) || limit > T64V_EFFECT_EVENT_RECORDS_M839 ||
        (event_mask & ~UINT32_C(0x7fff)) || disabled > 1)
        return T64V_ROM_ERR_PARAM;
    for (unsigned i = 0; i < T64V_EFFECT_EVENT_CHANNELS_M839; ++i)
        if (counters[i] >= table->moduli[i])
            return T64V_ROM_ERR_PARAM;

    T64VEffectEventPlanM839 next = {0};
    memcpy(next.counters, counters, sizeof next.counters);
    if (!disabled) {
        for (unsigned i = 0; i < T64V_EFFECT_EVENT_CHANNELS_M839; ++i) {
            const uint32_t flag = UINT32_C(1) << i;
            if (!(event_mask & flag))
                continue;
            unsigned first = table->bases[i] + next.counters[i];
            if ((int)first >= limit)
                continue;
            next.counters[i] = (uint8_t)((next.counters[i] + 1U) % table->moduli[i]);
            if (i == 13) {
                unsigned second = table->bases[i] + next.counters[i];
                /* Original partial advance: the first record isn't
                 * queued unless the second one is also in range. */
                if ((int)second >= limit)
                    continue;
                next.counters[i] = (uint8_t)((next.counters[i] + 1U) % table->moduli[i]);
                next.record_slots[next.record_count] = (uint8_t)first;
                next.gain_bits[next.record_count++] = table->gain_bits[i];
                next.record_slots[next.record_count] = (uint8_t)second;
                next.gain_bits[next.record_count++] = table->gain_bits[i];
            } else {
                next.record_slots[next.record_count] = (uint8_t)first;
                next.gain_bits[next.record_count++] = table->gain_bits[i];
            }
            next.emitted_event_mask |= flag;
        }
    }
    *out = next;
    return T64V_ROM_OK;
}
