#ifndef T64V_MUSIC_VOICE_H
#define T64V_MUSIC_VOICE_H

#include "t64v_music_sample.h"

enum { T64V_MUSIC_VOICE_BUFFER_SAMPLES = 64 };

typedef struct {
    T64VMusicSample *sample;
    uint32_t step, fraction, advance;
    size_t first, end;
    int ended;
    int16_t pcm[T64V_MUSIC_VOICE_BUFFER_SAMPLES];
    double unbent_step;
} T64VMusicVoice;

/* Borrow a freshly opened sample for exclusive playback by this voice.
 * The source sample and ROM must remain open, live, and at their original
 * addresses. Pitch uses the requested note, sample key base and detune.
 * Output rate is in frames per second (8–48 kHz). */
int t64v_music_voice_init(T64VMusicVoice *voice, T64VMusicSample *sample,
                          unsigned note, unsigned output_rate);

/* Calculate a new pitch step relative to the initial tuning. Return
 * zero if the result is out of range. Committing the new step does not
 * reset the sample phase or change PCM already rendered. */
uint32_t t64v_music_voice_bent_step(const T64VMusicVoice *voice, int cents);

/* Render mono PCM at the configured pitch. At end of input, hold the last
 * sample to the fractional end and then supply silence. If a source read
 * fails, written counts only completed output frames. Retry the remaining
 * frames on the same voice. State, output and written must be disjoint. */
int t64v_music_voice_render(T64VMusicVoice *voice, int16_t *output,
                            size_t frames, size_t *written);

#endif
