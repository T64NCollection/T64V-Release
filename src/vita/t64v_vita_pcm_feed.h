#ifndef T64V_VITA_PCM_FEED_H
#define T64V_VITA_PCM_FEED_H

#include "../platform/t64v_pcm_resampler.h"
#include "t64v_vita_pcm_stream.h"

#include <stdbool.h>

enum {
    T64V_PCM_FEED_BATCH_FRAMES = 128,
    T64V_PCM_FEED_OUTPUT_FRAMES =
        T64V_PCM_FEED_BATCH_FRAMES * T64V_PCM_OUTPUT_RATE / T64V_PCM_MIN_INPUT_RATE
};

typedef struct {
    T64VVitaPcmStream *stream;
    T64VPcmResampler resampler;
    int16_t pending[T64V_PCM_FEED_OUTPUT_FRAMES * 2];
    size_t pending_frames;
    size_t pending_offset;
    uint64_t converted_frames;
    uint64_t submitted_frames;
    bool finishing;
} T64VVitaPcmFeed;

/* The caller owns the already started stream and uses the feed on its
 * producer thread. Both input and output counts are stereo frames. */
int t64v_vita_pcm_feed_init(T64VVitaPcmFeed *feed, T64VVitaPcmStream *stream,
                          unsigned input_rate);

/* Accepts at most T64V_PCM_FEED_BATCH_FRAMES input frames. A full queue
 * can leave the converted suffix pending. used_frames reports how much
 * input was consumed, even on backpressure or error. Retry only the
 * unconsumed input. A zero-frame write flushes pending output. */
int t64v_vita_pcm_feed_write(T64VVitaPcmFeed *feed, const int16_t *input,
                           size_t frames, size_t *used_frames);

/* Finalizes the resampler. Retry on T64V_PCM_STREAM_FULL before draining
 * the worker with t64v_vita_pcm_stream_finish. No further input is valid. */
int t64v_vita_pcm_feed_finish(T64VVitaPcmFeed *feed);

#endif
