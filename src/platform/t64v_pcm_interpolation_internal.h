#ifndef T64V_PCM_INTERPOLATION_INTERNAL_H
#define T64V_PCM_INTERPOLATION_INTERNAL_H

#include "t64v_pcm_voice.h"

static inline int16_t t64v_pcm_interpolate(int16_t first, int16_t second, uint32_t fraction)
{
    const int64_t scaled = (int64_t)first * (T64V_PCM_VOICE_ONE - fraction) +
                           (int64_t)second * fraction;
    const int64_t bias = scaled < 0 ? -T64V_PCM_VOICE_ONE / 2 : T64V_PCM_VOICE_ONE / 2;
    return (int16_t)((scaled + bias) / T64V_PCM_VOICE_ONE);
}

#endif
