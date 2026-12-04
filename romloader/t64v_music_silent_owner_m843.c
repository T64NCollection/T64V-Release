#include "t64v_music_silent_owner_m843.h"
#include "t64v_board_buffers_internal.h"
#include <string.h>

_Static_assert(T64V_MUSIC_EFFECTS_ONLY_TRACK_M843 < 32,
               "independent silent track must fit the READY track set");

int t64v_music_selection_effects_only_m843(T64VMusicSelection *selection,
    T64VRom *rom, const T64VMusicBank *bank, unsigned rate, unsigned tempo_us)
{
    if (!selection || !rom || !bank || !bank->control ||
        bank->index != T64V_MUSIC_BANK_SEQUENCE)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer buffers[] = {
        {selection, sizeof *selection}, {rom, sizeof *rom},
        {rom->cache, rom->cache_size}, {bank, sizeof *bank},
        {bank->control, bank->length},
    };
    if (!t64v_board_buffers_disjoint(buffers, sizeof buffers / sizeof buffers[0]))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    T64VMusicPlayer *player = &selection->player;
    const int playing = player->rom != NULL;
    if (playing && (player->rom != rom || player->bank != bank ||
                    player->tempo.rate != rate || player->block_frames))
        return T64V_ROM_ERR_PARAM;

    const unsigned slot = player->schedule.working == selection->working[0] ? 1U : 0U;
    uint8_t *sequence = selection->working[slot];
    /* 16 big-endian channel offsets + division at byte 64, followed
     * by a delta-zero End-of-Track event. The original S1 parser and
     * schedule accept this single silent source-independent clock.
     * Effects remain valid after the track reaches its end marker. */
    memset(sequence, 0, T64V_MUSIC_SILENT_SEQUENCE_BYTES_M843);
    sequence[3] = T64V_MUSIC_HEADER_M782;
    sequence[67] = 96; /* 96 ticks/quarter; irrelevant with zero notes. */
    sequence[68] = 0;
    sequence[69] = 0xff;
    sequence[70] = 0x2f;

    if (playing)
        return t64v_music_player_switch_sequence(player, sequence,
                                                  T64V_MUSIC_SILENT_SEQUENCE_BYTES_M843,
                                                  tempo_us);
    return t64v_music_player_init(player, rom, bank, sequence,
                                  T64V_MUSIC_SILENT_SEQUENCE_BYTES_M843,
                                  rate, tempo_us);
}
