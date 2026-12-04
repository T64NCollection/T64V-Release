#include "t64v_vita_music_silence_m843.h"

int t64v_vita_music_session_effects_only_m843(T64VVitaMusicSession *session,
    T64VRom *rom, const T64VMusicBank *bank, unsigned tempo_us)
{
    if (!session || !rom || !bank || session->closing)
        return T64V_ROM_ERR_PARAM;
    const T64VMusicPlayer *player = &session->selection.player;
    if (player->rom == rom && player->bank == bank &&
        session->track == T64V_MUSIC_EFFECTS_ONLY_TRACK_M843 &&
        session->tempo_us == tempo_us)
        return 0;
    if (player->block_frames)
        return T64V_PCM_STREAM_FULL;
    int rc = t64v_music_selection_effects_only_m843(
        &session->selection, rom, bank, T64V_PCM_OUTPUT_RATE, tempo_us);
    if (!rc) {
        session->selection.player.recover_sample_reads = true;
        session->track = T64V_MUSIC_EFFECTS_ONLY_TRACK_M843;
        session->tempo_us = tempo_us;
    }
    return rc;
}
