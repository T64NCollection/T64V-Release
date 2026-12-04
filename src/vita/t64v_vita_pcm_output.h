#ifndef T64V_VITA_PCM_OUTPUT_H
#define T64V_VITA_PCM_OUTPUT_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    int port;
    int block_frames;
} T64VVitaPcmOutput;

/* Zero-initialize before opening. Each instance has one owning thread.
 * Writes may block and belong on the audio thread. The PCM format is
 * 48 kHz signed 16-bit interleaved stereo. */
int t64v_vita_pcm_open(T64VVitaPcmOutput *output, int block_frames);
/* Write and drain return the SDK status. Nonnegative means success. */
int t64v_vita_pcm_write(const T64VVitaPcmOutput *output, const int16_t *samples, size_t frames);
int t64v_vita_pcm_drain(const T64VVitaPcmOutput *output);
/* Close releases the port. Drain first when the queued tail must play. */
int t64v_vita_pcm_close(T64VVitaPcmOutput *output);

#endif
