#include "t64v_vita_pcm_pacing.h"

enum {
    PCM_QUEUE_DEFAULT_BLOCKS = 3,
    PCM_RENDER_DEFAULT_BLOCKS = 2,
};

int t64v_vita_pcm_refill(T64VVitaPcmStream *stream, unsigned queue_blocks, unsigned render_blocks,
                         T64VVitaPcmPump pump, void *context)
{
    if (!stream || !pump || queue_blocks > T64V_PCM_STREAM_QUEUE_BLOCKS ||
        render_blocks > T64V_PCM_STREAM_QUEUE_BLOCKS)
        return -1;

    const unsigned blocks = queue_blocks ? queue_blocks : PCM_QUEUE_DEFAULT_BLOCKS;
    const int target = (int)(blocks * T64V_PCM_STREAM_BLOCK_FRAMES);
    int queued = t64v_vita_pcm_stream_queued_frames(stream);
    if (queued < 0)
        return queued;
    if (queued >= target)
        return 0;

    int rc = pump(context, 0);
    if (rc)
        return rc;
    queued = t64v_vita_pcm_stream_queued_frames(stream);
    if (queued < 0)
        return queued;
    if (queued >= target)
        return 0;

    unsigned room = (unsigned)(target - queued);
    const unsigned limit = (render_blocks ? render_blocks : PCM_RENDER_DEFAULT_BLOCKS) *
                           T64V_PCM_STREAM_BLOCK_FRAMES;
    size_t budget = room < limit ? room : limit;
    return pump(context, budget);
}
