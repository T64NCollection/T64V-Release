#include "t64v_pcm_resampler.h"

#include <string.h>

static int valid_rate(unsigned rate)
{
    return rate >= T64V_PCM_MIN_INPUT_RATE && rate <= T64V_PCM_OUTPUT_RATE;
}

int t64v_pcm_resampler_init(T64VPcmResampler *state, unsigned input_rate)
{
    if (!state || !valid_rate(input_rate))
        return -1;
    *state = (T64VPcmResampler){.input_rate = input_rate};
    return 0;
}

static int interpolate(int16_t left, int16_t right, int phase)
{
    int32_t sum = (int32_t)left * (T64V_PCM_OUTPUT_RATE - phase) + (int32_t)right * phase;
    /* Round positive and negative PCM symmetrically. */
    sum += sum < 0 ? -T64V_PCM_OUTPUT_RATE / 2 : T64V_PCM_OUTPUT_RATE / 2;
    return sum / T64V_PCM_OUTPUT_RATE;
}

static int valid_output(const T64VPcmResampler *state, const int16_t *output,
                        size_t capacity, const size_t *output_frames)
{
    return state && valid_rate(state->input_rate) && state->buffered <= 2 &&
           state->phase < T64V_PCM_OUTPUT_RATE && output_frames &&
           (!capacity || output) && capacity <= SIZE_MAX / (2 * sizeof *output);
}

static void render(T64VPcmResampler *state, const int16_t *input, size_t input_frames,
                   size_t *consumed, int16_t *output, size_t capacity, size_t *produced)
{
    *consumed = 0;
    *produced = 0;
    while (*produced < capacity) {
        while (state->buffered < 2 && *consumed < input_frames) {
            memcpy(state->window[state->buffered], input + *consumed * 2, sizeof state->window[0]);
            ++state->buffered;
            ++*consumed;
        }
        if (!state->buffered || (state->buffered == 1 && !state->finishing))
            break;

        const int16_t *left = state->window[0];
        const int16_t *right = state->window[state->buffered - 1];
        for (unsigned channel = 0; channel < 2; ++channel)
            output[*produced * 2 + channel] = (int16_t)interpolate(left[channel], right[channel], (int)state->phase);
        ++*produced;

        state->phase += state->input_rate;
        if (state->phase >= T64V_PCM_OUTPUT_RATE) {
            state->phase -= T64V_PCM_OUTPUT_RATE;
            if (state->buffered == 2)
                memcpy(state->window[0], state->window[1], sizeof state->window[0]);
            --state->buffered;
        }
    }
}

/* At the output rate, one source frame is still held for the next call.
 * Preserve the existing consume/produce counts and the last-frame drain. */
static void copy_native_rate(T64VPcmResampler *state, const int16_t *input,
                             size_t input_frames, size_t *consumed, int16_t *output,
                             size_t capacity, size_t *produced)
{
    *consumed = 0;
    *produced = 0;
    if (!capacity || !input_frames)
        return;
    const size_t carried = state->buffered;
    const size_t available = input_frames - (1 - carried);
    const size_t frames = available < capacity ? available : capacity;
    const size_t from_input = frames - carried;
    const size_t stereo_bytes = sizeof state->window[0];
    if (carried)
        memcpy(output, state->window[0], stereo_bytes);
    if (from_input)
        memcpy(output + 2 * carried, input, from_input * stereo_bytes);
    memcpy(state->window[0], input + 2 * from_input, stereo_bytes);
    if (frames)
        memcpy(state->window[1], state->window[0], stereo_bytes);
    state->buffered = 1;
    *consumed = from_input + 1;
    *produced = frames;
}

int t64v_pcm_resampler_process(T64VPcmResampler *state, const int16_t *input,
                              size_t input_frames, size_t *consumed_frames,
                              int16_t *output, size_t output_capacity, size_t *output_frames)
{
    if (!valid_output(state, output, output_capacity, output_frames) || state->finishing ||
        !consumed_frames || consumed_frames == output_frames ||
        (input_frames && !input) || input_frames > SIZE_MAX / (2 * sizeof *input))
        return -1;
    if (state->input_rate == T64V_PCM_OUTPUT_RATE && !state->phase && state->buffered < 2)
        copy_native_rate(state, input, input_frames, consumed_frames, output, output_capacity, output_frames);
    else
        render(state, input, input_frames, consumed_frames, output, output_capacity, output_frames);
    return 0;
}

int t64v_pcm_resampler_finish(T64VPcmResampler *state, int16_t *output,
                             size_t output_capacity, size_t *output_frames)
{
    if (!valid_output(state, output, output_capacity, output_frames))
        return -1;
    state->finishing = 1;
    size_t consumed;
    render(state, NULL, 0, &consumed, output, output_capacity, output_frames);
    return 0;
}
