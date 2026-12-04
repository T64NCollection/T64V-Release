#ifndef T64V_VITA_PCM_PRODUCER_H
#define T64V_VITA_PCM_PRODUCER_H

#include "t64v_vita_pcm_feed.h"

typedef int (*T64VVitaPcmRender)(void *context, int16_t *output, size_t frames, size_t *written);

typedef struct {
    T64VVitaPcmFeed pcm;
    int16_t input[T64V_PCM_FEED_BATCH_FRAMES * 2];
    size_t input_frames, input_offset;
    int source_status;
    bool finishing;
} T64VVitaPcmProducer;

/* The caller owns the started stream and uses the producer on the
 * stream's controlling thread. */
int t64v_vita_pcm_producer_init(T64VVitaPcmProducer *producer, T64VVitaPcmStream *stream,
                               unsigned rate);

/* Render into the supplied stereo buffer, setting written to the valid
 * prefix even on error. Return 0 or a negative source error. The caller
 * supplies a source-frame budget and the renderer's context. A zero
 * budget flushes pending output and skips the renderer. A successful
 * short render ends this pump. The frame count must be disjoint from
 * the producer and renderer's state. FULL is output backpressure. */
int t64v_vita_pcm_producer_pump(T64VVitaPcmProducer *producer, T64VVitaPcmRender render,
                               void *context, size_t budget, size_t *rendered_frames);

/* Submit buffered PCM and the conversion tail before finishing the
 * stream. Retry on FULL. The producer accepts no more input. */
int t64v_vita_pcm_producer_finish(T64VVitaPcmProducer *producer);

#endif
