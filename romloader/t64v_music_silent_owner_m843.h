#ifndef T64V_MUSIC_SILENT_OWNER_M843_H
#define T64V_MUSIC_SILENT_OWNER_M843_H

#include "t64v_music_player.h"

/* Private developer track identity, never a source-ROM sequence index.
 * It is strictly larger than 0..13 and distinct from the round-exit
 * sentinel 14. The real source still owns all waveform/music samples. */
enum { T64V_MUSIC_EFFECTS_ONLY_TRACK_M843 = T64V_MUSIC_SEQUENCE_COUNT_M782 + 1,
       T64V_MUSIC_SILENT_SEQUENCE_BYTES_M843 = T64V_MUSIC_HEADER_M782 + 3 };

/* Start/switch the EXISTING source-backed playback owner using a
 * structurally valid, note-free S1 control sequence (zero music notes).
 * This merely supplies an audio clock; original-ROM effect samples are
 * injected into the same player with t64v_music_player_play_effect.
 * All source bytes are generated controls, not original game media.
 * Writes only the other (currently unborrowed) sequence buffer and
 * preserves the active player on a validation failure. Rate, ROM and
 * source sequence bank must match an existing selection if active.
 * No allocation, threads, sample ROM I/O or PCM output here. */
int t64v_music_selection_effects_only_m843(T64VMusicSelection *selection,
    T64VRom *rom, const T64VMusicBank *bank, unsigned rate, unsigned tempo_us);

#endif
