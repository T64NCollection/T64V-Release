#include "t64v_music_voice.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_pcm_interpolation_internal.h"
#include "t64v_pcm_resampler.h"

#include <math.h>
#include <string.h>

static uint32_t quantize_step(double step)
{
    if (!(step >= 0.5 && step + 0.5 < (double)UINT32_MAX + 1.0))
        return 0;
    return (uint32_t)(step + 0.5);
}

uint32_t t64v_music_voice_bent_step(const T64VMusicVoice *voice, int cents)
{
    return voice ? quantize_step(voice->unbent_step * exp2(cents / 1200.0)) : 0;
}

int t64v_music_voice_init(T64VMusicVoice *voice, T64VMusicSample *sample,
                          unsigned note, unsigned output_rate)
{
    if (!sample || sample->stream.context != sample || !sample->rom ||
        note > 127 || output_rate < T64V_PCM_MIN_INPUT_RATE || output_rate > T64V_PCM_OUTPUT_RATE)
        return T64V_ROM_ERR_PARAM;
    T64VRom *rom = sample->rom;
    const T64VBoardBuffer buffers[] = {
        {voice, sizeof *voice}, {sample, sizeof *sample},
        {rom, sizeof *rom}, {rom->cache, rom->cache_size},
    };
    if (!t64v_board_buffers_disjoint(buffers, 4) || sample->stream.position)
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    int cents = ((int)note - sample->sound.key_base) * 100 + sample->sound.detune_cents;
    double scaled = exp2(cents / 1200.0) * sample->sample_rate * T64V_PCM_VOICE_ONE / output_rate;
    uint32_t step = quantize_step(scaled);
    if (!step)
        return T64V_ROM_ERR_BOUND;
    *voice = (T64VMusicVoice){.sample = sample, .step = step, .unbent_step = scaled};
    return 0;
}

/* Advance the source position owed by past output, then load the current
 * sample and, when needed, its successor. Keep any PCM decoded before a
 * short read so retrying never consumes the same source samples twice. */
static int prepare_samples(T64VMusicVoice *voice, size_t need)
{
    for (;;) {
        size_t available = voice->end - voice->first;
        size_t skip = voice->advance < available ? voice->advance : available;
        voice->first += skip;
        voice->advance -= (uint32_t)skip;
        available -= skip;
        if (voice->ended || (!voice->advance && available >= need))
            return 0;

        if (available)
            voice->pcm[0] = voice->pcm[voice->first];
        voice->first = 0;
        voice->end = available;
        size_t count = 0;
        size_t request = T64V_MUSIC_VOICE_BUFFER_SAMPLES - available;
        int rc = t64v_music_sample_read(voice->sample, voice->pcm + available, request, &count);
        voice->end += count;
        if (rc)
            return rc;
        voice->ended = count < request;
    }
}

int t64v_music_voice_render(T64VMusicVoice *voice, int16_t *output,
                            size_t frames, size_t *written)
{
    if (!voice || !voice->sample || !voice->sample->rom ||
        frames > SIZE_MAX / sizeof *output || !voice->step)
        return T64V_ROM_ERR_PARAM;

    T64VMusicSample *sample = voice->sample;
    T64VRom *rom = sample->rom;
    const T64VBoardBuffer buffers[] = {
        {voice, sizeof *voice}, {sample, sizeof *sample}, {rom, sizeof *rom},
        {rom->cache, rom->cache_size}, {output, frames * sizeof *output}, {written, sizeof *written},
    };
    if (!t64v_board_buffers_disjoint(buffers, 6))
        return T64V_ROM_ERR_PARAM;

    *written = 0;
    if (!frames)
        return 0;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    while (*written < frames) {
        int rc = prepare_samples(voice, voice->fraction ? 2 : 1);
        if (rc)
            return rc;
        if (voice->first == voice->end) {
            memset(output + *written, 0, (frames - *written) * sizeof *output);
            *written = frames;
            break;
        }
        int16_t first = voice->pcm[voice->first];
        int16_t second = voice->first + 1 < voice->end ? voice->pcm[voice->first + 1] : first;
        output[(*written)++] = t64v_pcm_interpolate(first, second, voice->fraction);

        uint64_t phase = (uint64_t)voice->fraction + voice->step;
        voice->advance = (uint32_t)(phase / T64V_PCM_VOICE_ONE);
        voice->fraction = (uint32_t)(phase % T64V_PCM_VOICE_ONE);
    }
    return 0;
}
