#include "t64v_vita_pcm_stream.h"
#include "t64v_vita_pcm_output.h"

#include <psp2/kernel/error.h>
#include <psp2/kernel/threadmgr.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = T64V_PCM_STREAM_QUEUE_BLOCKS, SAMPLES = 2 * T64V_PCM_STREAM_BLOCK_FRAMES, WAKE = 1 };
_Static_assert(ATOMIC_INT_LOCK_FREE == 2, "the PCM queue needs lock-free cursors");
_Static_assert((CAPACITY & (CAPACITY - 1)) == 0, "capacity must be a power of two");

struct T64VVitaPcmStream {
    atomic_uint written;
    atomic_uint read;
    atomic_uint stopping;
    atomic_int device_error;
    int16_t queue[CAPACITY][SAMPLES];
    int16_t pending[SAMPLES];
    size_t pending_frames;
    SceUID event;
    SceUID thread;
    T64VVitaPcmOutput output;
    unsigned played;
    int joined;
    int worker_status;
};

static int consume(T64VVitaPcmStream *stream)
{
    unsigned read = 0;
    int16_t blocks[2][SAMPLES];
    for (;;) {
        const unsigned written = atomic_load_explicit(&stream->written, memory_order_acquire);
        if (read == written) {
            if (atomic_load_explicit(&stream->stopping, memory_order_acquire)) {
                /* The producer published all accepted blocks before stopping. */
                if (read == atomic_load_explicit(&stream->written, memory_order_acquire))
                    return t64v_vita_pcm_drain(&stream->output);
                continue;
            }
            SceUInt timeout = 20000;
            unsigned bits;
            int rc = sceKernelWaitEventFlag(stream->event, WAKE, SCE_EVENT_WAITCLEAR_PAT,
                                            &bits, &timeout);
            if (rc < 0 && rc != (int)SCE_KERNEL_ERROR_WAIT_TIMEOUT)
                return rc;
            continue;
        }
        /* Rotate the worker-owned blocks while the native port plays the
         * prior submission. Release the queue slot after copying it. */
        int16_t *block = blocks[read & 1U];
        memcpy(block, stream->queue[read & (CAPACITY - 1)], sizeof blocks[0]);
        atomic_store_explicit(&stream->read, ++read, memory_order_release);
        int rc = t64v_vita_pcm_write(&stream->output, block, T64V_PCM_STREAM_BLOCK_FRAMES);
        if (rc < 0)
            return rc;
        ++stream->played;
    }
}

static int audio_thread(SceSize arg_size, void *args)
{
    T64VVitaPcmStream *stream;
    if (arg_size != sizeof stream)
        return -1;
    memcpy(&stream, args, sizeof stream);
    int rc = t64v_vita_pcm_open(&stream->output, T64V_PCM_STREAM_BLOCK_FRAMES);
    if (!rc) {
        rc = consume(stream);
        int close_rc = t64v_vita_pcm_close(&stream->output);
        if (rc >= 0)
            rc = close_rc;
    }
    if (rc < 0)
        atomic_store_explicit(&stream->device_error, rc, memory_order_release);
    return rc;
}

int t64v_vita_pcm_stream_start(T64VVitaPcmStream **out)
{
    if (!out || *out)
        return -1;
    T64VVitaPcmStream *stream = calloc(1, sizeof *stream);
    if (!stream)
        return -1;
    atomic_init(&stream->written, 0);
    atomic_init(&stream->read, 0);
    atomic_init(&stream->stopping, 0);
    atomic_init(&stream->device_error, 0);
    stream->event = sceKernelCreateEventFlag("T64V PCM work", 0, 0, NULL);
    int rc = stream->event;
    if (rc < 0)
        goto fail;
    stream->thread = sceKernelCreateThread("T64V PCM output", audio_thread, 0x10000100,
                                           0x4000, 0, SCE_KERNEL_THREAD_CPU_AFFINITY_MASK_DEFAULT, NULL);
    rc = stream->thread;
    if (rc < 0)
        goto delete_event;
    rc = sceKernelStartThread(stream->thread, sizeof stream, &stream);
    if (rc < 0) {
        sceKernelDeleteThread(stream->thread);
        goto delete_event;
    }
    *out = stream;
    return 0;

delete_event:
    sceKernelDeleteEventFlag(stream->event);
fail:
    free(stream);
    return rc;
}

static int enqueue_block(T64VVitaPcmStream *stream, const int16_t *samples, size_t frames)
{
    const int error = atomic_load_explicit(&stream->device_error, memory_order_acquire);
    if (error < 0)
        return error;
    const unsigned written = atomic_load_explicit(&stream->written, memory_order_relaxed);
    const unsigned read = atomic_load_explicit(&stream->read, memory_order_acquire);
    if (written - read == CAPACITY)
        return T64V_PCM_STREAM_FULL;

    int16_t *dst = stream->queue[written & (CAPACITY - 1)];
    const size_t prefix = stream->pending_frames * 2;
    const size_t total = prefix + frames * 2;
    if (prefix)
        memcpy(dst, stream->pending, prefix * sizeof *dst);
    if (frames)
        memcpy(dst + prefix, samples, frames * 2 * sizeof *dst);
    if (total < SAMPLES)
        memset(dst + total, 0, (SAMPLES - total) * sizeof *dst);
    stream->pending_frames = 0;

    atomic_store_explicit(&stream->written, written + 1, memory_order_release);
    /* The timeout lets the worker recheck committed state after a missed wake. */
    (void)sceKernelSetEventFlag(stream->event, WAKE);
    return 0;
}

int t64v_vita_pcm_stream_write(T64VVitaPcmStream *stream, const int16_t *samples,
                             size_t frames, size_t *accepted_frames)
{
    if (!accepted_frames)
        return -1;
    *accepted_frames = 0;
    if (!stream || (frames && !samples) || frames > SIZE_MAX / (2 * sizeof *samples) ||
        atomic_load_explicit(&stream->stopping, memory_order_relaxed))
        return -1;

    const int error = atomic_load_explicit(&stream->device_error, memory_order_acquire);
    if (error < 0)
        return error;
    size_t block_space = T64V_PCM_STREAM_BLOCK_FRAMES - stream->pending_frames;
    while (frames >= block_space) {
        const int rc = enqueue_block(stream, samples, block_space);
        if (rc)
            return rc;
        samples += block_space * 2;
        frames -= block_space;
        *accepted_frames += block_space;
        block_space = T64V_PCM_STREAM_BLOCK_FRAMES;
    }
    if (frames) {
        memcpy(stream->pending + stream->pending_frames * 2, samples,
               frames * 2 * sizeof *samples);
        stream->pending_frames += frames;
        *accepted_frames += frames;
    }
    return 0;
}

int t64v_vita_pcm_stream_submit(T64VVitaPcmStream *stream, const int16_t *samples, size_t frames)
{
    if (!stream || frames != T64V_PCM_STREAM_BLOCK_FRAMES || stream->pending_frames)
        return -1;
    size_t accepted;
    return t64v_vita_pcm_stream_write(stream, samples, frames, &accepted);
}

int t64v_vita_pcm_stream_queued_frames(const T64VVitaPcmStream *stream)
{
    if (!stream)
        return -1;
    const int error = atomic_load_explicit(&stream->device_error, memory_order_acquire);
    if (error < 0)
        return error;
    const unsigned written = atomic_load_explicit(&stream->written, memory_order_relaxed);
    const unsigned read = atomic_load_explicit(&stream->read, memory_order_acquire);
    return (int)((written - read) * T64V_PCM_STREAM_BLOCK_FRAMES + stream->pending_frames);
}

static int release_stream(T64VVitaPcmStream **out)
{
    T64VVitaPcmStream *stream = *out;
    int rc = t64v_vita_pcm_close(&stream->output);
    if (rc < 0)
        return rc;
    if (stream->thread >= 0) {
        rc = sceKernelDeleteThread(stream->thread);
        if (rc < 0)
            return rc;
        stream->thread = -1;
    }
    rc = sceKernelDeleteEventFlag(stream->event);
    if (rc < 0)
        return rc;
    free(stream);
    *out = NULL;
    return 0;
}

int t64v_vita_pcm_stream_release_failed(T64VVitaPcmStream **out)
{
    if (!out || !*out)
        return -1;
    T64VVitaPcmStream *stream = *out;
    const int failure = atomic_load_explicit(&stream->device_error, memory_order_acquire);
    if (failure >= 0)
        return -1;
    if (!stream->joined) {
        SceKernelThreadInfo info = {.size = sizeof info};
        const int rc = sceKernelGetThreadInfo(stream->thread, &info);
        if (rc < 0)
            return rc;
        if (!(info.status & SCE_THREAD_DORMANT))
            return 1;

        /* An errored worker has already closed or attempted to close the
         * port. A dormant thread cannot touch these resources again. */
        stream->joined = 1;
        stream->worker_status = failure;
    }
    return release_stream(out);
}

int t64v_vita_pcm_stream_finish(T64VVitaPcmStream **out, unsigned *played_blocks)
{
    if (!out || !*out)
        return -1;
    T64VVitaPcmStream *stream = *out;
    if (!stream->joined) {
        while (stream->pending_frames &&
               !atomic_load_explicit(&stream->stopping, memory_order_relaxed)) {
            if (enqueue_block(stream, NULL, 0) != T64V_PCM_STREAM_FULL)
                break;
            int rc = sceKernelDelayThread(1000);
            if (rc < 0)
                return rc;
        }
        atomic_store_explicit(&stream->stopping, 1, memory_order_release);
        (void)sceKernelSetEventFlag(stream->event, WAKE);
        int rc = sceKernelWaitThreadEnd(stream->thread, &stream->worker_status, NULL);
        if (rc < 0)
            return rc;
        stream->joined = 1;
    }
    if (played_blocks)
        *played_blocks = stream->played;
    const int status = stream->worker_status;
    const int rc = release_stream(out);
    return rc < 0 ? rc : status;
}
