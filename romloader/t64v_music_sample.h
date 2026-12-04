#ifndef T64V_MUSIC_SAMPLE_H
#define T64V_MUSIC_SAMPLE_H

#include "t64v_music_bank.h"
#include "t64v_vadpcm_stream.h"

#ifdef T64V_READY_SAMPLE_CACHE_M836
/* Optional runtime-only sequence sample cache. Call after authenticating
 * the user ROM and before playback; release after the worker has drained.
 * A failed prepare leaves the normal per-voice streaming path available.
 * No caller must hold a reference to this cache after release. */
int t64v_music_sample_cache_prepare_m836(T64VRom *rom);
void t64v_music_sample_cache_release_m836(void);
#endif

#ifdef T64V_EFFECT_SAMPLE_CACHE_M838
/* Optional ROM-authenticated effects-bank waveform prefetch; call on the
 * main thread before starting effect playback. Release only after all audio
 * producers and PCM workers have finished. A failed prepare preserves the
 * streaming fallback; there is no embedded ROM data or per-frame disk I/O. */
int t64v_music_effect_sample_cache_prepare_m838(T64VRom *rom);
void t64v_music_effect_sample_cache_release_m838(void);
#endif

enum { T64V_MUSIC_SAMPLE_CACHE_FRAMES = 32 };

typedef struct {
    T64VRom *rom;
    T64VMusicSound sound;
    unsigned sample_rate;
    T64VVadpcmBook book;
    T64VVadpcmStream stream;
    uint32_t cache_first, cache_count;
    uint8_t cache[T64V_MUSIC_SAMPLE_CACHE_FRAMES * T64V_VADPCM_FRAME_BYTES];
} T64VMusicSample;

/* Select a bank sound and prepare its PCM stream. Return 1 on success,
 * 0 for an empty program or unmatched note, or a negative error.
 * The output stays unchanged unless a sound is opened. The authenticated
 * ROM must remain open. Keep the opened sample at its original address
 * for playback. The bank control buffer is needed only during open. */
int t64v_music_sample_open(T64VMusicSample *sample, T64VRom *rom, const T64VMusicBank *bank,
                           unsigned program, unsigned note, unsigned velocity);

/* Open a sound from program zero of the effects bank by its index in
 * the original sound registration order. The same stream and lifetime
 * rules apply. If no sound opens, sample stays unchanged. */
int t64v_music_effect_sample_open(T64VMusicSample *sample, T64VRom *rom,
                                  const T64VMusicBank *bank, unsigned effect);

/* Read mono PCM. The stream can return partial output before an error.
 * The failed sample can be retried. Output and written must be disjoint
 * from the sample, ROM handle, ROM cache, and each other. */
int t64v_music_sample_read(T64VMusicSample *sample, int16_t *output, size_t capacity, size_t *written);

#endif
