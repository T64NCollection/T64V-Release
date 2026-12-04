#include "t64v_vita_music_feed.h"
#include "t64v_board_buffers_internal.h"

static int disjoint(const T64VVitaMusicFeed *feed, const T64VMusicPlayer *player,
                    const size_t *rendered)
{
    const T64VRom *rom = player->rom;
    const T64VMusicBank *bank = player->bank;
    const T64VBoardBuffer buffers[] = {
        {feed, sizeof *feed}, {player, sizeof *player}, {rom, sizeof *rom},
        {rom->cache, rom->cache_size}, {bank, sizeof *bank}, {bank->control, bank->length},
        {player->schedule.working, player->schedule.length}, {rendered, rendered ? sizeof *rendered : 0},
    };
    return t64v_board_buffers_disjoint(buffers, sizeof buffers / sizeof buffers[0]);
}

int t64v_vita_music_feed_init(T64VVitaMusicFeed *feed, T64VMusicPlayer *player,
                            T64VVitaPcmStream *stream)
{
    if (!player || !player->rom || !player->bank || !stream || !disjoint(feed, player, NULL))
        return T64V_ROM_ERR_PARAM;
    int rc = t64v_vita_pcm_producer_init(&feed->producer, stream, player->tempo.rate);
    if (!rc)
        feed->player = player;
    return rc;
}

static int render_music(void *context, int16_t *output, size_t frames, size_t *written)
{
    return t64v_music_player_render(context, output, frames, written);
}

int t64v_vita_music_feed_pump(T64VVitaMusicFeed *feed, size_t budget, size_t *rendered_frames)
{
    if (!feed || !feed->player || !rendered_frames || !disjoint(feed, feed->player, rendered_frames))
        return T64V_ROM_ERR_PARAM;
    return t64v_vita_pcm_producer_pump(&feed->producer, render_music, feed->player,
                                      budget, rendered_frames);
}

int t64v_vita_music_feed_finish(T64VVitaMusicFeed *feed)
{
    if (!feed || !feed->player)
        return T64V_ROM_ERR_PARAM;
    return t64v_vita_pcm_producer_finish(&feed->producer);
}
