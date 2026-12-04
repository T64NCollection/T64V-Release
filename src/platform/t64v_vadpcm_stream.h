#ifndef T64V_VADPCM_STREAM_H
#define T64V_VADPCM_STREAM_H

#include "t64v_vadpcm.h"

typedef int (*T64VVadpcmReadFrame)(void *context, uint32_t frame_index,
                                   uint8_t frame[T64V_VADPCM_FRAME_BYTES]);

typedef struct {
    const T64VVadpcmBook *book;
    T64VVadpcmReadFrame read_frame;
    void *context;
    uint32_t sample_count, position;
    uint32_t loop_start, loop_end, repeats;
    uint32_t cached_frame;
    T64VVadpcmHistory history, loop_history;
    int16_t decoded[T64V_VADPCM_FRAME_SAMPLES];
} T64VVadpcmStream;

/* Read one compressed frame on request. The callback fills nine bytes
 * and returns 0 on success or a negative error. The book and source
 * remain valid and stable throughout playback. sample_count is the
 * number of PCM samples in all complete frames.
 *
 * Use zero repeats for a one-shot, UINT32_MAX for an indefinite loop,
 * or a finite count of additional passes through [loop_start, loop_end).
 * The stream captures predictor history before decoding the block that
 * contains loop_start, then reuses it when returning to that block.
 * After its final finite repeat it continues to the end of the sample. */
int t64v_vadpcm_stream_init(T64VVadpcmStream *stream, const T64VVadpcmBook *book,
                            T64VVadpcmReadFrame read_frame, void *context,
                            uint32_t sample_count, uint32_t loop_start,
                            uint32_t loop_end, uint32_t repeats);

/* Return 0 after filling the request or reaching the end of the sample.
 * written counts the samples produced. A frame read or decode error
 * returns a negative result and preserves the position of the failed
 * sample for retry. Samples already returned still count in written.
 * Output, written, and stream must be disjoint. */
int t64v_vadpcm_stream_read(T64VVadpcmStream *stream, int16_t *output,
                            size_t capacity, size_t *written);

#endif
