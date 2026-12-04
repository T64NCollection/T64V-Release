#ifndef T64V_PCM_TEMPO_H
#define T64V_PCM_TEMPO_H

#include <stdint.h>

enum { T64V_PCM_TEMPO_MAX_DIVISION = 32767, T64V_PCM_TEMPO_MAX_US = 16777215 };

typedef struct {
    unsigned rate, division, tempo_us;
    uint64_t remainder;
} T64VPcmTempo;

/* Use a fixed sample rate (8–48 kHz) and ticks per quarter note.
 * tempo_us is the duration of one quarter note in microseconds. */
int t64v_pcm_tempo_init(T64VPcmTempo *clock, unsigned rate, unsigned division,
                        unsigned tempo_us);

/* Apply the tempo from the next tick. Keep the fractional sample phase. */
int t64v_pcm_tempo_set(T64VPcmTempo *clock, unsigned tempo_us);

/* Convert the relative tick count to the number of whole newly elapsed
 * stereo frames. The clock carries the fractional part to the next call.
 * frames must be separate from clock. Neither object changes on error. */
int t64v_pcm_tempo_advance(T64VPcmTempo *clock, uint32_t ticks, uint64_t *frames);

#endif
