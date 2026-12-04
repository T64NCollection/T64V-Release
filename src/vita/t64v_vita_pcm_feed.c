#include "t64v_vita_pcm_feed.h"

int t64v_vita_pcm_feed_init(T64VVitaPcmFeed *feed, T64VVitaPcmStream *stream,
                          unsigned input_rate)
{
    if (!feed || !stream)
        return -1;
    *feed = (T64VVitaPcmFeed){0};
    const int rc = t64v_pcm_resampler_init(&feed->resampler, input_rate);
    if (!rc)
        feed->stream = stream;
    return rc;
}

static int flush(T64VVitaPcmFeed *feed)
{
    if (feed->pending_offset == feed->pending_frames)
        return 0;
    size_t accepted;
    const int rc = t64v_vita_pcm_stream_write(feed->stream,
        feed->pending + feed->pending_offset * 2,
        feed->pending_frames - feed->pending_offset, &accepted);
    feed->pending_offset += accepted;
    feed->submitted_frames += accepted;
    return rc;
}

int t64v_vita_pcm_feed_write(T64VVitaPcmFeed *feed, const int16_t *input,
                           size_t frames, size_t *used_frames)
{
    if (!used_frames)
        return -1;
    *used_frames = 0;
    if (!feed || !feed->stream || feed->finishing ||
        (frames && !input) || frames > T64V_PCM_FEED_BATCH_FRAMES)
        return -1;

    int rc = flush(feed);
    if (rc || !frames)
        return rc;

    rc = t64v_pcm_resampler_process(&feed->resampler, input, frames, used_frames,
                                  feed->pending, T64V_PCM_FEED_OUTPUT_FRAMES,
                                  &feed->pending_frames);
    if (rc)
        return rc;
    feed->pending_offset = 0;
    feed->converted_frames += feed->pending_frames;
    return flush(feed);
}

int t64v_vita_pcm_feed_finish(T64VVitaPcmFeed *feed)
{
    if (!feed || !feed->stream)
        return -1;

    feed->finishing = true;
    int rc = flush(feed);
    if (rc)
        return rc;

    /* The converter retains at most two source frames, so the same
     * buffer used for a complete batch holds its entire final tail. */
    rc = t64v_pcm_resampler_finish(&feed->resampler, feed->pending,
                                 T64V_PCM_FEED_OUTPUT_FRAMES, &feed->pending_frames);
    if (rc)
        return rc;
    feed->pending_offset = 0;
    feed->converted_frames += feed->pending_frames;
    return flush(feed);
}
