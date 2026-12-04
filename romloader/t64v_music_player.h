#ifndef T64V_MUSIC_PLAYER_H
#define T64V_MUSIC_PLAYER_H

#include "t64v_music_schedule.h"
#include "t64v_music_voice.h"
#include "t64v_pcm_mixer.h"
#include <stdbool.h>

enum { T64V_MUSIC_PLAYER_BLOCK = 32 };

typedef struct {
    uint64_t next_frame;
    unsigned fraction;
    float depth_cents;
    uint16_t period, phase;
    int16_t cents;
} T64VMusicVibratoState;

typedef struct {
    T64VMusicSample sample;
    T64VMusicVoice voice;
    T64VMusicVibratoState vibrato;
    uint64_t end_tick, order;
    unsigned decay_frames, release_frames;
    uint8_t velocity, attack_level, decay_level;
    uint8_t channel, note, active, attacking, releasing, sustained, volume, effect, priority;
} T64VMusicPlayerVoice;

typedef struct {
    T64VMusicPlayerVoice incoming;
    T64VMusicEnvelope envelope;
    uint64_t frame;
    uint8_t pan;
} T64VMusicPlayerHandoff;

typedef struct {
    T64VRom *rom;
    const T64VMusicBank *bank;
    T64VMusicSchedule schedule;
    T64VMusicScheduledEvent next;
    T64VPcmTempo tempo;
    uint64_t tick, tick_frame, frame, next_order;
    uint8_t programs[16], sustain[16], volume[16], pan[16], priority[16];
    int bends[16];
    T64VMusicVibrato vibrato[16];
    int has_event, sequence_done;
    unsigned master_gain;
    bool mute_music; /* Omit sequenced voices from the mix on the render owner. */
    bool recover_sample_reads; /* Optional owner policy, set after init. */
    uint8_t block_read_failures[T64V_PCM_MIX_MAX_PANNED_VOICES];
    T64VMusicPlayerVoice voices[T64V_PCM_MIX_MAX_PANNED_VOICES];
    T64VMusicPlayerHandoff handoffs[T64V_PCM_MIX_MAX_PANNED_VOICES];
    T64VPcmMixVoice mix[T64V_PCM_MIX_MAX_PANNED_VOICES];
    uint8_t voice_pan[T64V_PCM_MIX_MAX_PANNED_VOICES];
    size_t block_frames, delivered;
    size_t filled[T64V_PCM_MIX_MAX_PANNED_VOICES];
    int16_t mono[T64V_PCM_MIX_MAX_PANNED_VOICES][T64V_MUSIC_PLAYER_BLOCK];
    int16_t stereo[2 * T64V_MUSIC_PLAYER_BLOCK];
} T64VMusicPlayer;

typedef struct {
    T64VMusicPlayer player;
    uint8_t working[2][T64V_MUSIC_BUFFER_M782];
} T64VMusicSelection;

/* Start a sequence on an authenticated ROM and the sequence bank.
 * Keep the player at its original address. The bank and ROM must stay
 * live, and the writable sequence belongs to this player until done.
 * All borrowed inputs and the player must be disjoint. */
int t64v_music_player_init(T64VMusicPlayer *player, T64VRom *rom, const T64VMusicBank *bank,
                           uint8_t *sequence, size_t length, unsigned rate, unsigned tempo_us);

/* Switch to a fresh, writable sequence on the same bank and output clock.
 * Call on the render owner after a completed render. Buffers must be
 * disjoint, including the current sequence. On success the old sequence
 * can be discarded. Music fades for up to the replacement fade duration
 * before the first new event. Effects, queued effects and master gain
 * carry through. A rejected switch leaves the player and buffers intact. */
int t64v_music_player_switch_sequence(T64VMusicPlayer *player, uint8_t *sequence, size_t length,
                                      unsigned tempo_us);

/* Validate the assigned track's sequence header, initial bank program
 * and scheduler setup using scratch storage. Return 0 or a negative
 * error. The render path still reads sample data and processes events. */
int t64v_music_player_check_track(T64VRom *rom, const T64VMusicBank *bank,
                                  unsigned index, unsigned rate, unsigned tempo_us);

/* Start or switch a track from an authenticated source by ordinal.
 * Start with a zero-initialized selection kept at its original address.
 * Keep the ROM, bank and output rate for subsequent selections. Use
 * the embedded player for rendering, gain and effects. Call on its
 * render owner between completed renders. A failed selection can
 * change the spare buffer while the active player remains intact. */
int t64v_music_selection_play(T64VMusicSelection *selection, T64VRom *rom,
                               const T64VMusicBank *bank, unsigned index, unsigned rate,
                               unsigned tempo_us);

/* Validate an effect's metadata, voice setup and declared sample range
 * at the chosen output rate. Return 1 for a valid sound, 0 for an empty
 * program, or a negative error. Sample data is read by the renderer. */
int t64v_music_player_check_effect(T64VRom *rom, const T64VMusicBank *bank,
                                    unsigned effect, unsigned rate);

/* Start an indexed sound from the effects bank at the next output frame.
 * Level and pan are 0–127. Pitch uses the sample root and detune.
 * Call on the render owner after a completed render. Return 1 if started,
 * 0 if the sound is absent or all 24 voices are busy, or a negative error.
 * The bank is borrowed for this call only. */
int t64v_music_player_play_effect(T64VMusicPlayer *player, const T64VMusicBank *bank,
                                  unsigned effect, unsigned level, unsigned pan);

/* Accept an effect with priority 0–127. A free voice starts immediately.
 * When full, the lowest eligible priority fades before its replacement
 * starts. Equal priorities favor the oldest physical allocation. Return
 * 1 for an immediate or queued start, 0 when no sound or slot is
 * available, or a negative error. The same render and bank rules apply. */
int t64v_music_player_play_effect_priority(T64VMusicPlayer *player, const T64VMusicBank *bank,
                                           unsigned effect, unsigned level, unsigned pan,
                                           unsigned priority);

/* Set the master gain for music and effects on the render owner between
 * completed renders. Range is 0–32767, with 32767 after initialization.
 * New voices use the new target. Active voices retarget their current
 * envelope stage, and voices in release keep their current fade.
 * Return 0 on success or a negative error. */
int t64v_music_player_set_master_gain(T64VMusicPlayer *player, unsigned gain);

/* Fill interleaved stereo frames. Channels start on the first populated
 * program. In-range program changes affect later notes.
 * Envelope stages use the selected instrument's timings. Release uses
 * note duration, note-off or the end of the sequence. Per-channel pitch
 * bend retunes voices in place and combines with an instrument's sine
 * vibrato. Sustain can defer a note's release.
 * MIDI volume and pan update sound on the selected channel. Program
 * defaults and CC16 set the priority of future notes.
 * A full pool of 24 voices drops the new note. Output and written must be
 * disjoint from the player and all borrowed inputs. After a read error,
 * retry starting at written; unfinished mixed frames stay in the player.
 * The optional recover_sample_reads policy allows one effect retry
 * and two music retries per voice in a block before dropping the
 * unreadable voice and continuing the mix. */
int t64v_music_player_render(T64VMusicPlayer *player, int16_t *output,
                             size_t frames, size_t *written);

#endif
