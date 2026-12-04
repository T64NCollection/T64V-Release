#ifndef T64V_MUSIC_BANK_H
#define T64V_MUSIC_BANK_H

#include "t64v_rom_reader.h"

enum {
    T64V_MUSIC_BANK_SEQUENCE = 0,
    T64V_MUSIC_BANK_EFFECTS = 1,
    T64V_MUSIC_BANK_COUNT = 2,
    T64V_MUSIC_BANK_CONTROL_MAX = 13040,
};

typedef struct {
    const uint8_t *control;
    size_t length;
    unsigned index;
    unsigned program_count;
    uint32_t sample_rate;
    uint32_t bank_offset;
} T64VMusicBank;

typedef struct {
    uint8_t type, rate, depth, delay;
} T64VMusicVibrato;

typedef struct {
    uint32_t control_offset;
    unsigned sound_count;
    uint8_t volume, pan, priority;
    int16_t bend_cents;
    T64VMusicVibrato vibrato;
} T64VMusicProgram;

typedef struct {
    uint32_t sound_offset, envelope_offset, keymap_offset, wave_offset;
    uint32_t sample_offset; /* absolute ROM offset */
    uint32_t sample_bytes, sample_frames;
    uint32_t book_offset, book_order, book_predictors;
    uint32_t loop_offset;          /* zero when a wave has no loop */
    uint32_t loop_start, loop_end; /* decoded frame indices */
    uint32_t loop_count;
    uint8_t velocity_min, velocity_max, key_min, key_max, key_base;
    int8_t detune_cents;
    uint8_t pan, volume;
} T64VMusicSound;

typedef struct {
    uint32_t attack_us, decay_us, release_us;
    uint8_t attack_level, decay_level;
} T64VMusicEnvelope;

/* Borrow the exact control block for one of the two native banks.
 * Keep the control block alive and immutable during the bank's use.
 * Relative offsets in program and sound results refer to this block. */
int t64v_music_bank_parse(const uint8_t *control, size_t length, unsigned index,
                          T64VMusicBank *bank);

/* Read a bank's control block from the authenticated ROM into caller
 * storage. The control buffer can change on I/O or parse failure. The
 * output bank is committed only on success. Buffers must be disjoint. */
int t64v_rom_music_bank_read(T64VRom *rom, unsigned index, uint8_t *control,
                            size_t capacity, T64VMusicBank *bank);

/* Return 1 for a populated program or sound, 0 for an empty program
 * slot, and a negative error for an invalid index or record. Output
 * is modified only on a successful lookup and must be disjoint. */
int t64v_music_bank_program(const T64VMusicBank *bank, unsigned program, T64VMusicProgram *out);
int t64v_music_bank_sound(const T64VMusicBank *bank, unsigned program,
                          unsigned sound, T64VMusicSound *out);

/* Select the source sound for a MIDI note and velocity (0 through 127).
 * Key and velocity bounds are inclusive. Preserve the source's midpoint
 * selection on overlapping ranges. Return 1 for a match, 0 for an empty
 * program or a gap, and a negative error on invalid input or data.
 * Output is modified only when a sound is found. */
int t64v_music_bank_select_sound(const T64VMusicBank *bank, unsigned program,
                                 unsigned note, unsigned velocity, T64VMusicSound *out);

/* Read the envelope at a selected sound's control offset. Timings are
 * nonnegative microseconds and levels are 0 through 127. The output is
 * modified only on success (0) and must be disjoint from the bank. */
int t64v_music_bank_envelope(const T64VMusicBank *bank, uint32_t offset, T64VMusicEnvelope *out);

#endif
