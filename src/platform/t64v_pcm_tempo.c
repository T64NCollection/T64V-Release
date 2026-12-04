#include "t64v_pcm_tempo.h"
#include "t64v_pcm_resampler.h"

enum { US_PER_SECOND = 1000000 };

static int valid_tempo(unsigned tempo_us)
{
    return tempo_us && tempo_us <= T64V_PCM_TEMPO_MAX_US;
}

static int valid_rate_and_division(unsigned rate, unsigned division)
{
    return rate >= T64V_PCM_MIN_INPUT_RATE && rate <= T64V_PCM_OUTPUT_RATE &&
           division && division <= T64V_PCM_TEMPO_MAX_DIVISION;
}

static uint64_t denominator(unsigned division)
{
    return (uint64_t)division * US_PER_SECOND;
}

static int valid_clock(const T64VPcmTempo *clock)
{
    return clock && valid_rate_and_division(clock->rate, clock->division) &&
           valid_tempo(clock->tempo_us) && clock->remainder < denominator(clock->division);
}

int t64v_pcm_tempo_init(T64VPcmTempo *clock, unsigned rate, unsigned division,
                        unsigned tempo_us)
{
    if (!clock || !valid_rate_and_division(rate, division) || !valid_tempo(tempo_us))
        return -1;
    *clock = (T64VPcmTempo){.rate = rate, .division = division, .tempo_us = tempo_us};
    return 0;
}

int t64v_pcm_tempo_set(T64VPcmTempo *clock, unsigned tempo_us)
{
    if (!valid_clock(clock) || !valid_tempo(tempo_us))
        return -1;
    clock->tempo_us = tempo_us;
    return 0;
}

int t64v_pcm_tempo_advance(T64VPcmTempo *clock, uint32_t ticks, uint64_t *frames)
{
    if (!frames || !valid_clock(clock))
        return -1;

    const uint64_t per_quarter = (uint64_t)clock->rate * clock->tempo_us;
    const uint32_t tail_ticks = ticks % clock->division;
    const uint32_t whole_ticks = ticks - tail_ticks;
    /* Compute whole quarters separately. Multiplying per_quarter by a
     * full uint32_t tick count could overflow, even at valid tempos. */
    const uint64_t scaled_tail =
        (per_quarter % US_PER_SECOND) * whole_ticks + per_quarter * tail_ticks + clock->remainder;
    const uint64_t scale = denominator(clock->division);
    *frames = (per_quarter / US_PER_SECOND) * (whole_ticks / clock->division) + scaled_tail / scale;
    clock->remainder = scaled_tail % scale;
    return 0;
}
