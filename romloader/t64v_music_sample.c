#include "t64v_music_sample.h"
#include "t64v_board_buffers_internal.h"

#include <string.h>

#ifdef T64V_READY_SAMPLE_CACHE_M836
/* Source-only, opt-in cache for the authenticated sequence-bank waveform
 * region. The bytes are loaded from the owner's ROM at runtime; no ROM
 * samples are bundled in the project or its private VPK. This separate
 * cache leaves the 64 KiB gameplay-artwork ROM cache intact. */
enum {
    MUSIC_SAMPLE_START_M836 = 0x522a0U,
    MUSIC_SAMPLE_END_M836 = 0x137420U,
    MUSIC_SAMPLE_LOAD_CHUNK_M836 = 4096U,
};
static uint8_t music_source_bytes[MUSIC_SAMPLE_END_M836 - MUSIC_SAMPLE_START_M836];
static T64VRom *music_source_rom;

int t64v_music_sample_cache_prepare_m836(T64VRom *rom)
{
    music_source_rom = NULL;
    if (!rom || !rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    if (rom->length < MUSIC_SAMPLE_END_M836)
        return T64V_ROM_ERR_BOUND;
    for (size_t i = 0; i < sizeof music_source_bytes; i += MUSIC_SAMPLE_LOAD_CHUNK_M836) {
        size_t count = sizeof music_source_bytes - i;
        if (count > MUSIC_SAMPLE_LOAD_CHUNK_M836)
            count = MUSIC_SAMPLE_LOAD_CHUNK_M836;
        int rc = t64v_rom_read(rom, MUSIC_SAMPLE_START_M836 + (uint32_t)i,
                               music_source_bytes + i, count);
        if (rc) {
            memset(music_source_bytes, 0, sizeof music_source_bytes);
            return rc;
        }
    }
    music_source_rom = rom;
    return T64V_ROM_OK;
}

void t64v_music_sample_cache_release_m836(void)
{
    music_source_rom = NULL;
    memset(music_source_bytes, 0, sizeof music_source_bytes);
}
#endif

#ifdef T64V_EFFECT_SAMPLE_CACHE_M838
/* A separate, optional runtime cache for ALL effect-bank waveforms in the
 * authenticated Japanese Tetris 64 ROM. The original B1 sound bank has 82
 * sound records backed by 15 waveform ranges, all within this contiguous
 * original ROM interval (M838 owner-ROM verification). This does NOT bundle
 * game bytes, overlap the existing music cache, or replace artwork caching.
 * When prefetch fails, reads use the original per-voice streaming fallback. */
enum {
    EFFECT_SAMPLE_START_M838 = 0x13de70U,
    EFFECT_SAMPLE_END_M838 = 0x16c710U,
    EFFECT_SAMPLE_LOAD_CHUNK_M838 = 4096U,
};
static uint8_t effect_source_bytes[EFFECT_SAMPLE_END_M838 - EFFECT_SAMPLE_START_M838];
static T64VRom *effect_source_rom;

int t64v_music_effect_sample_cache_prepare_m838(T64VRom *rom)
{
    effect_source_rom = NULL;
    /* An invalid or reused session cannot retain bytes from an earlier ROM. */
    memset(effect_source_bytes, 0, sizeof effect_source_bytes);
    if (!rom || !rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    if (rom->length < EFFECT_SAMPLE_END_M838)
        return T64V_ROM_ERR_BOUND;
    for (size_t i = 0; i < sizeof effect_source_bytes; i += EFFECT_SAMPLE_LOAD_CHUNK_M838) {
        size_t count = sizeof effect_source_bytes - i;
        if (count > EFFECT_SAMPLE_LOAD_CHUNK_M838)
            count = EFFECT_SAMPLE_LOAD_CHUNK_M838;
        int rc = t64v_rom_read(rom, EFFECT_SAMPLE_START_M838 + (uint32_t)i,
                               effect_source_bytes + i, count);
        if (rc) {
            memset(effect_source_bytes, 0, sizeof effect_source_bytes);
            return rc;
        }
    }
    effect_source_rom = rom;
    return T64V_ROM_OK;
}

void t64v_music_effect_sample_cache_release_m838(void)
{
    effect_source_rom = NULL;
    memset(effect_source_bytes, 0, sizeof effect_source_bytes);
}
#endif

static int read_frame(void *context, uint32_t index, uint8_t *frame)
{
    T64VMusicSample *sample = context;
    uint32_t frames = sample->sound.sample_bytes / T64V_VADPCM_FRAME_BYTES;
    if (index >= frames)
        return T64V_ROM_ERR_BOUND;

    if (index < sample->cache_first || index - sample->cache_first >= sample->cache_count) {
        uint32_t first = index - index % T64V_MUSIC_SAMPLE_CACHE_FRAMES;
        uint32_t count = frames - first;
        if (count > T64V_MUSIC_SAMPLE_CACHE_FRAMES)
            count = T64V_MUSIC_SAMPLE_CACHE_FRAMES;
        uint32_t offset = sample->sound.sample_offset + first * T64V_VADPCM_FRAME_BYTES;
        sample->cache_count = 0;
        size_t size = count * T64V_VADPCM_FRAME_BYTES;
        int from_cache = 0;
#ifdef T64V_READY_SAMPLE_CACHE_M836
        if (sample->rom == music_source_rom && offset >= MUSIC_SAMPLE_START_M836 &&
            (uint64_t)(offset - MUSIC_SAMPLE_START_M836) + size <= sizeof music_source_bytes) {
            memcpy(sample->cache, music_source_bytes + offset - MUSIC_SAMPLE_START_M836, size);
            from_cache = 1;
        }
#endif
#ifdef T64V_EFFECT_SAMPLE_CACHE_M838
        if (!from_cache && sample->rom == effect_source_rom &&
            offset >= EFFECT_SAMPLE_START_M838 &&
            (uint64_t)(offset - EFFECT_SAMPLE_START_M838) + size <= sizeof effect_source_bytes) {
            memcpy(sample->cache, effect_source_bytes + offset - EFFECT_SAMPLE_START_M838, size);
            from_cache = 1;
        }
#endif
        if (!from_cache) {
            int rc = t64v_rom_read(sample->rom, offset, sample->cache, size);
            if (rc)
                return rc;
        }
        sample->cache_first = first;
        sample->cache_count = count;
    }
    size_t offset = (index - sample->cache_first) * T64V_VADPCM_FRAME_BYTES;
    memcpy(frame, sample->cache + offset, T64V_VADPCM_FRAME_BYTES);
    return 0;
}

static int open_sample(T64VMusicSample *sample, T64VRom *rom, const T64VMusicBank *bank,
                       unsigned program, unsigned key, unsigned velocity, int by_sound_index)
{
    if (!rom || !bank)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer buffers[] = {
        {sample, sizeof *sample}, {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {bank, sizeof *bank}, {bank->control, bank->length},
    };
    if (!t64v_board_buffers_disjoint(buffers, 5))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    T64VMusicSample next = {.rom = rom, .sample_rate = bank->sample_rate};
    int rc = by_sound_index ? t64v_music_bank_sound(bank, program, key, &next.sound)
                            : t64v_music_bank_select_sound(bank, program, key, velocity, &next.sound);
    if (rc <= 0)
        return rc;
    const T64VMusicSound *sound = &next.sound;
    if (sound->sample_offset > rom->length || sound->sample_bytes > rom->length - sound->sample_offset)
        return T64V_ROM_ERR_BOUND;

    size_t book_bytes = 8 + 16U * sound->book_order * sound->book_predictors;
    rc = t64v_vadpcm_book_read(&next.book, bank->control + sound->book_offset, book_bytes);
    if (rc)
        return T64V_ROM_ERR_FORMAT;

    rc = t64v_vadpcm_stream_init(&next.stream, &next.book, read_frame, sample,
                                 sound->sample_frames, sound->loop_start, sound->loop_end,
                                 sound->loop_count);
    if (rc)
        return T64V_ROM_ERR_BOUND;
    next.stream.book = &sample->book;
    *sample = next;
    return 1;
}

int t64v_music_sample_open(T64VMusicSample *sample, T64VRom *rom, const T64VMusicBank *bank,
                           unsigned program, unsigned note, unsigned velocity)
{
    return open_sample(sample, rom, bank, program, note, velocity, 0);
}

int t64v_music_effect_sample_open(T64VMusicSample *sample, T64VRom *rom,
                                  const T64VMusicBank *bank, unsigned effect)
{
    if (!bank || bank->index != T64V_MUSIC_BANK_EFFECTS)
        return T64V_ROM_ERR_PARAM;
    return open_sample(sample, rom, bank, 0, effect, 0, 1);
}

int t64v_music_sample_read(T64VMusicSample *sample, int16_t *output, size_t capacity, size_t *written)
{
    if (!sample || !sample->rom || sample->stream.context != sample ||
        capacity > SIZE_MAX / sizeof *output)
        return T64V_ROM_ERR_PARAM;
    T64VRom *rom = sample->rom;
    const T64VBoardBuffer buffers[] = {
        {sample, sizeof *sample}, {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {output, capacity * sizeof *output}, {written, sizeof *written},
    };
    if (!t64v_board_buffers_disjoint(buffers, 5))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified) {
        *written = 0;
        return T64V_ROM_ERR_REVISION;
    }
    return t64v_vadpcm_stream_read(&sample->stream, output, capacity, written);
}
