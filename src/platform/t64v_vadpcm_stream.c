#include "t64v_vadpcm_stream.h"

#include <string.h>

int t64v_vadpcm_stream_init(T64VVadpcmStream *stream, const T64VVadpcmBook *book,
                            T64VVadpcmReadFrame read_frame, void *context,
                            uint32_t sample_count, uint32_t loop_start,
                            uint32_t loop_end, uint32_t repeats)
{
    if (!stream || !book || !book->predictors || book->predictors > T64V_VADPCM_MAX_PREDICTORS ||
        !read_frame || !sample_count || sample_count % T64V_VADPCM_FRAME_SAMPLES ||
        (loop_end ? loop_start >= loop_end || loop_end > sample_count : loop_start || repeats))
        return -1;

    *stream = (T64VVadpcmStream){
        .book = book, .read_frame = read_frame, .context = context, .sample_count = sample_count,
        .loop_start = loop_start, .loop_end = loop_end, .repeats = repeats, .cached_frame = UINT32_MAX,
    };
    return 0;
}

static int load_frame(T64VVadpcmStream *stream, uint32_t index, int wrapping)
{
    uint8_t frame[T64V_VADPCM_FRAME_BYTES];
    int rc = stream->read_frame(stream->context, index, frame);
    if (rc)
        return rc < 0 ? rc : -1;

    T64VVadpcmHistory seed = wrapping ? stream->loop_history : stream->history;
    T64VVadpcmHistory history = seed;
    rc = t64v_vadpcm_decode_frame(stream->book, frame, sizeof frame, &history, stream->decoded);
    if (rc)
        return rc;
    if (stream->repeats && index == stream->loop_start / T64V_VADPCM_FRAME_SAMPLES)
        stream->loop_history = seed;
    stream->history = history;
    stream->cached_frame = index;
    return 0;
}

int t64v_vadpcm_stream_read(T64VVadpcmStream *stream, int16_t *output,
                            size_t capacity, size_t *written)
{
    if (!stream || !stream->read_frame || !written ||
        (capacity && !output) || capacity > SIZE_MAX / sizeof *output)
        return -1;

    *written = 0;
    while (*written < capacity) {
        int wrapping = stream->repeats && stream->position == stream->loop_end;
        uint32_t position = wrapping ? stream->loop_start : stream->position;
        if (position == stream->sample_count)
            break;

        uint32_t index = position / T64V_VADPCM_FRAME_SAMPLES;
        if (stream->cached_frame != index) {
            int rc = load_frame(stream, index, wrapping);
            if (rc)
                return rc;
        }
        if (wrapping && stream->repeats != UINT32_MAX)
            --stream->repeats;

        size_t offset = position % T64V_VADPCM_FRAME_SAMPLES;
        size_t count = T64V_VADPCM_FRAME_SAMPLES - offset;
        if (stream->repeats && stream->loop_end - position < count)
            count = stream->loop_end - position;
        if (capacity - *written < count)
            count = capacity - *written;
        memcpy(output + *written, stream->decoded + offset, count * sizeof *output);
        stream->position = position + (uint32_t)count;
        *written += count;
    }
    return 0;
}
