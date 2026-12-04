#ifndef T64V_MUSIC_GAIN_INTERNAL_H
#define T64V_MUSIC_GAIN_INTERNAL_H

#include <stdint.h>

enum { T64V_MUSIC_MASTER_MAX = 32767 };

/* Levels are 7-bit, master gain is 15-bit, and tremolo is at its default.
 * Keep each truncation before the final Q15 multiplication. */
static inline unsigned t64v_music_note_gain(unsigned velocity, unsigned envelope,
                                            unsigned channel_volume, unsigned sample_volume,
                                            unsigned master_gain)
{
    uint32_t note = (127U * velocity * envelope) >> 6;
    uint32_t volume = (channel_volume * sample_volume * master_gain) >> 14;
    return (note * volume) >> 15;
}

/* The synth squares each note target before starting its gain ramp. */
static inline unsigned t64v_music_synth_gain(unsigned note_gain)
{
    return (note_gain * note_gain) >> 15;
}

#endif
