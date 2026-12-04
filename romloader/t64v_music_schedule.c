#include "t64v_music_schedule.h"
#include "t64v_board_buffers_internal.h"

#define TRACK_MASK ((1U << T64V_MUSIC_TRACK_COUNT_M782) - 1U)

int t64v_music_schedule_init(T64VMusicSchedule *schedule, uint8_t *working, size_t length,
                            unsigned rate, unsigned tempo_us)
{
    const T64VBoardBuffer regions[] = {{schedule, sizeof *schedule}, {working, length}};
    if (!working || !t64v_board_buffers_disjoint(regions, 2))
        return T64V_ROM_ERR_PARAM;

    T64VMusicSequenceM782 sequence;
    int rc = t64v_music_sequence_header_m782(working, length, &sequence);
    if (rc)
        return rc;

    T64VMusicSchedule next = {
        .working = working, .length = length, .active_tracks = sequence.track_mask,
    };
    if (t64v_pcm_tempo_init(&next.tempo, rate, sequence.division, tempo_us))
        return T64V_ROM_ERR_PARAM;
    for (unsigned i = 0; i < T64V_MUSIC_TRACK_COUNT_M782; ++i) {
        if (next.active_tracks & (1U << i)) {
            rc = t64v_music_event_reader_init_m788(&sequence, i, &next.tracks[i]);
            if (rc)
                return rc;
        }
    }
    *schedule = next;
    return 0;
}

int t64v_music_schedule_next(T64VMusicSchedule *schedule, T64VMusicScheduledEvent *out)
{
    if (!schedule)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {schedule, sizeof *schedule}, {schedule->working, schedule->length}, {out, sizeof *out},
    };
    if (!schedule->working || !t64v_board_buffers_disjoint(regions, 3))
        return T64V_ROM_ERR_PARAM;
    if (schedule->active_tracks & ~TRACK_MASK)
        return T64V_ROM_ERR_BOUND;
    if (!schedule->active_tracks)
        return 0;

    unsigned track = T64V_MUSIC_TRACK_COUNT_M782;
    uint64_t tick = 0;
    for (unsigned i = 0; i < T64V_MUSIC_TRACK_COUNT_M782; ++i) {
        if (!(schedule->active_tracks & (1U << i)))
            continue;
        if (track == T64V_MUSIC_TRACK_COUNT_M782 || schedule->tracks[i].next_tick < tick) {
            track = i;
            tick = schedule->tracks[i].next_tick;
        }
    }

    /* One event span can be at most one VLQ delay on an active track.
     * Check the clock before parsing a possible counter-changing event. */
    if (tick < schedule->tick || tick - schedule->tick > UINT32_MAX)
        return T64V_ROM_ERR_BOUND;
    T64VPcmTempo tempo = schedule->tempo;
    uint64_t advanced;
    if (t64v_pcm_tempo_advance(&tempo, (uint32_t)(tick - schedule->tick), &advanced) ||
        advanced > UINT64_MAX - schedule->frame)
        return T64V_ROM_ERR_BOUND;

    T64VMusicEventReaderM788 reader = schedule->tracks[track];
    T64VMusicScheduledEvent next = {.frame = schedule->frame + advanced, .track = track};
    int rc = t64v_music_event_next_playback_m789(schedule->working, schedule->length,
                                               &reader, &next.event);
    if (rc != 1)
        return rc < 0 ? rc : T64V_ROM_ERR_BOUND;
    if (next.event.kind == T64V_MUSIC_EVENT_TEMPO_M788 &&
        t64v_pcm_tempo_set(&tempo, next.event.tempo_us))
        return T64V_ROM_ERR_BOUND;
    if (next.event.kind == T64V_MUSIC_EVENT_TRACK_END_M788)
        schedule->active_tracks &= ~(1U << track);
    schedule->tracks[track] = reader;
    schedule->tempo = tempo;
    schedule->tick = tick;
    schedule->frame = next.frame;
    *out = next;
    return 1;
}
