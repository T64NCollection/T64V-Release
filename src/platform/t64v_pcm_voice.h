#ifndef T64V_PCM_VOICE_H
#define T64V_PCM_VOICE_H

#include <stddef.h>
#include <stdint.h>

enum { T64V_PCM_VOICE_ONE = 65536 };

typedef struct {
    const int16_t *samples;
    uint32_t length, loop_start, loop_end, step;
    uint64_t position;
} T64VPcmVoice;

/* Borrow immutable mono PCM samples and start at sample zero. step is
 * source samples per output frame in unsigned Q16.16 and must be positive.
 * Set both loop bounds to zero for a one-shot, or use [loop_start,loop_end).
 * Invalid arguments leave the voice unchanged. */
int t64v_pcm_voice_init(T64VPcmVoice *voice, const int16_t *samples, uint32_t length,
                        uint32_t loop_start, uint32_t loop_end, uint32_t step);

/* Render mono samples with linear interpolation. Looping joins the last
 * loop sample to its first. A one-shot holds its final sample through
 * the fractional end, then emits silence. Output must not alias state
 * or the sample array. */
int t64v_pcm_voice_render(T64VPcmVoice *voice, int16_t *output, size_t frames);

#endif
