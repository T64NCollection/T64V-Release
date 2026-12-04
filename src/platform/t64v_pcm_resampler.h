#ifndef T64V_PCM_RESAMPLER_H
#define T64V_PCM_RESAMPLER_H

#include <stddef.h>
#include <stdint.h>

enum { T64V_PCM_OUTPUT_RATE = 48000, T64V_PCM_MIN_INPUT_RATE = 8000 };

typedef struct {
    unsigned input_rate;
    unsigned phase;
    unsigned buffered;
    unsigned finishing;
    int16_t window[2][2];
} T64VPcmResampler;

/* Stream signed 16-bit interleaved stereo at 8–48 kHz to 48 kHz.
 * Linear interpolation retains up to two source frames and exact phase. */
int t64v_pcm_resampler_init(T64VPcmResampler *state, unsigned input_rate);

/* Uses as much input as needed to fill output. Counts are in stereo
 * frames. Output and input must not overlap. Count pointers are distinct.
 * Retry the unused input suffix on the next call. */
int t64v_pcm_resampler_process(T64VPcmResampler *state, const int16_t *input,
                              size_t input_frames, size_t *consumed_frames,
                              int16_t *output, size_t output_capacity, size_t *output_frames);

/* After all input has been submitted, repeat until output_frames is zero
 * with nonzero capacity. Holds the last sample for the fractional tail. */
int t64v_pcm_resampler_finish(T64VPcmResampler *state, int16_t *output,
                             size_t output_capacity, size_t *output_frames);

#endif
