#include "t64v_vita_music_session.h"

#include "t64v_vita_pcm_pacing.h"

static int pump_music(void *context, size_t budget)
{
    size_t rendered;
    return t64v_vita_music_feed_pump(context, budget, &rendered);
}

int t64v_vita_music_session_select(T64VVitaMusicSession *session, T64VRom *rom,
                                   const T64VMusicBank *bank, unsigned track, unsigned tempo_us)
{
    if (!session || !rom || !bank || session->closing || track >= T64V_MUSIC_SEQUENCE_COUNT_M782)
        return T64V_ROM_ERR_PARAM;
    const T64VMusicPlayer *player = &session->selection.player;
    if (player->rom == rom && player->bank == bank &&
        session->track == track && session->tempo_us == tempo_us)
        return 0;
    if (player->block_frames)
        return T64V_PCM_STREAM_FULL;

    int rc = t64v_music_selection_play(&session->selection, rom, bank, track,
                                       T64V_PCM_OUTPUT_RATE, tempo_us);
    if (!rc) {
        session->selection.player.recover_sample_reads = true;
        session->track = track;
        session->tempo_us = tempo_us;
    }
    return rc;
}

int t64v_vita_music_session_play_effect(T64VVitaMusicSession *session, const T64VMusicBank *bank,
                                        unsigned effect, unsigned level, unsigned pan, unsigned priority)
{
    if (!session || session->closing)
        return T64V_ROM_ERR_PARAM;
    T64VMusicPlayer *player = &session->selection.player;
    if (player->block_frames)
        return T64V_VITA_MUSIC_EFFECT_DEFERRED;
    return t64v_music_player_play_effect_priority(player, bank, effect, level, pan, priority);
}

int t64v_vita_music_session_service(T64VVitaMusicSession *session)
{
    if (!session || session->closing || session->queue_blocks > T64V_PCM_STREAM_QUEUE_BLOCKS ||
        session->render_blocks > T64V_PCM_STREAM_QUEUE_BLOCKS)
        return T64V_ROM_ERR_PARAM;
    if (!session->selection.player.rom)
        return 0;
    if (!session->stream) {
        int rc = t64v_vita_pcm_stream_start(&session->stream);
        if (rc)
            return rc;
        if (session->feed.player)
            session->feed.producer.pcm.stream = session->stream;
    }
    if (!session->feed.player) {
        int rc = t64v_vita_music_feed_init(&session->feed, &session->selection.player, session->stream);
        if (rc)
            return rc;
    }

    session->selection.player.mute_music = session->mute_music;
    int rc = t64v_vita_pcm_refill(session->stream, session->queue_blocks,
                                 session->render_blocks, pump_music, &session->feed);
    if (rc >= 0 || t64v_vita_pcm_stream_queued_frames(session->stream) >= 0)
        return rc;

    /* A failed port cannot play its old queue. Keep the feed's unsubmitted
     * PCM and resampler state for the next worker, without waiting here. */
    int released = t64v_vita_pcm_stream_release_failed(&session->stream);
    if (!released)
        session->feed.producer.pcm.stream = NULL;
    return released < 0 ? released : rc;
}

int t64v_vita_music_session_finish(T64VVitaMusicSession *session)
{
    if (!session)
        return T64V_ROM_ERR_PARAM;
    session->closing = true;
    if (!session->stream)
        return 0;

    int feed_status = session->feed.player ? t64v_vita_music_feed_finish(&session->feed) : 0;
    if (feed_status == T64V_PCM_STREAM_FULL)
        return feed_status;

    int stream_status = t64v_vita_pcm_stream_finish(&session->stream, NULL);
    return stream_status < 0 ? stream_status : feed_status;
}
