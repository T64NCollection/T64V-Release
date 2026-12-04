#ifndef T64V_VITA_PCM_STREAM_H
#define T64V_VITA_PCM_STREAM_H

#include <stddef.h>
#include <stdint.h>

enum { T64V_PCM_STREAM_BLOCK_FRAMES = 512, T64V_PCM_STREAM_QUEUE_BLOCKS = 64, T64V_PCM_STREAM_FULL = 1 };
typedef struct T64VVitaPcmStream T64VVitaPcmStream;

/* The controller of a stream must be a single thread. Set *stream to NULL
 * before starting. The output thread owns the native audio port. */
int t64v_vita_pcm_stream_start(T64VVitaPcmStream **stream);

/* Copies one complete interleaved stereo block. Returns 0 if accepted,
 * T64V_PCM_STREAM_FULL for backpressure, or a negative error. Never waits
 * for device output. The caller may reuse samples on return. Use write
 * when a partial block is pending. */
int t64v_vita_pcm_stream_submit(T64VVitaPcmStream *stream, const int16_t *samples, size_t frames);

/* Buffers interleaved stereo frames, including partial blocks. Returns 0
 * when all frames are accepted. On backpressure or error, accepted_frames
 * reports the accepted prefix. The count and PCM buffers must be separate. */
int t64v_vita_pcm_stream_write(T64VVitaPcmStream *stream, const int16_t *samples,
                             size_t frames, size_t *accepted_frames);

/* Snapshot of frames buffered on the producer side. The worker and native
 * port may already hold additional frames. Returns a negative error on failure. */
int t64v_vita_pcm_stream_queued_frames(const T64VVitaPcmStream *stream);

/* Check a failed worker without waiting for it. A return of 1 means it
 * is still exiting. Returns 0 and clears the handle after release.
 * A negative result retains the handle. Healthy streams are refused. */
int t64v_vita_pcm_stream_release_failed(T64VVitaPcmStream **stream);

/* Pads a partial final block with silence, then drains and joins the worker.
 * Returns a negative audio or cleanup error on failure. A retained non-NULL
 * handle supports retrying cleanup. */
int t64v_vita_pcm_stream_finish(T64VVitaPcmStream **stream, unsigned *played_blocks);

#endif
