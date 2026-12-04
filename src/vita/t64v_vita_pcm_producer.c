#include "t64v_vita_pcm_producer.h"
#include "t64v_board_buffers_internal.h"

int t64v_vita_pcm_producer_init(T64VVitaPcmProducer *producer, T64VVitaPcmStream *stream,
                               unsigned rate)
{
    if (!producer)
        return -1;
    int rc = t64v_vita_pcm_feed_init(&producer->pcm, stream, rate);
    if (rc)
        return rc;
    producer->input_frames = 0;
    producer->input_offset = 0;
    producer->source_status = 0;
    producer->finishing = false;
    return 0;
}

static int flush_input(T64VVitaPcmProducer *producer)
{
    int rc;
    do {
        size_t used;
        rc = t64v_vita_pcm_feed_write(&producer->pcm, producer->input + 2 * producer->input_offset,
                                    producer->input_frames - producer->input_offset, &used);
        producer->input_offset += used;
    } while (!rc && producer->input_offset != producer->input_frames);
    return rc;
}

static int take_source_status(T64VVitaPcmProducer *producer)
{
    int rc = producer->source_status;
    producer->source_status = 0;
    return rc;
}

int t64v_vita_pcm_producer_pump(T64VVitaPcmProducer *producer, T64VVitaPcmRender render,
                               void *context, size_t budget, size_t *rendered_frames)
{
    const T64VBoardBuffer buffers[] = {
        {producer, sizeof *producer}, {rendered_frames, sizeof *rendered_frames},
    };
    if (!t64v_board_buffers_disjoint(buffers, 2) || !producer->pcm.stream ||
        !render || producer->finishing)
        return -1;
    *rendered_frames = 0;
    bool short_render = false;
    for (;;) {
        int rc = flush_input(producer);
        if (rc)
            return rc;
        if (producer->source_status || *rendered_frames == budget || short_render)
            return take_source_status(producer);

        size_t count = budget - *rendered_frames;
        if (count > T64V_PCM_FEED_BATCH_FRAMES)
            count = T64V_PCM_FEED_BATCH_FRAMES;
        producer->input_offset = 0;
        producer->input_frames = 0;
        producer->source_status = render(context, producer->input, count, &producer->input_frames);
        if (producer->input_frames > count) {
            producer->input_frames = 0;
            producer->source_status = -1;
        } else if (producer->source_status > 0) {
            producer->source_status = -1;
        }
        short_render = producer->input_frames < count;
        *rendered_frames += producer->input_frames;
    }
}

int t64v_vita_pcm_producer_finish(T64VVitaPcmProducer *producer)
{
    if (!producer || !producer->pcm.stream)
        return -1;
    producer->finishing = true;
    if (!producer->pcm.finishing) {
        int rc = flush_input(producer);
        if (rc)
            return rc;
    }
    int rc = t64v_vita_pcm_feed_finish(&producer->pcm);
    return rc ? rc : take_source_status(producer);
}
