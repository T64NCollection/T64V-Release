#ifndef T64V_PCM_MIXER_H
#define T64V_PCM_MIXER_H

#include <stddef.h>
#include <stdint.h>

enum {
    T64V_PCM_MIX_MAX_VOICES = 8,
    T64V_PCM_MIX_MAX_PANNED_VOICES = 24,
    T64V_PCM_MIX_UNITY = 32768,
};

typedef struct {
    int gain;
    int step;
    int fraction;
    int error;
} T64VPcmMixGain;

typedef struct {
    T64VPcmMixGain channel[2];
    unsigned ramp_frames;
    unsigned ramp_remaining;
} T64VPcmMixVoice;

/* Zero-initialized voices start muted. Gains are 0 through UNITY.
 * A new ramp starts at the current gain and reaches its target on the
 * last ramp frame. A zero-length ramp updates the gain immediately. */
int t64v_pcm_mix_set_gains(T64VPcmMixVoice *voice, unsigned left, unsigned right,
                          unsigned ramp_frames);

/* Mix synchronous signed 16-bit mono voices into interleaved stereo.
 * Each source supplies frames samples, or NULL for silence, which still
 * advances its ramp. Buffers must not overlap. Zero voices gives silence. */
int t64v_pcm_mix(T64VPcmMixVoice voices[], const int16_t *const sources[],
                 size_t voice_count, int16_t *output, size_t frames);

/* Mix mono gain from lane zero and apply each voice's 0–127 pan after
 * its gain ramp using an equal-power Q15 curve. Accept up to 24 voices.
 * Both ramp lanes advance. */
int t64v_pcm_mix_panned(T64VPcmMixVoice voices[], const int16_t *const sources[],
                        const uint8_t pans[], size_t voice_count, int16_t *output, size_t frames);

#endif
