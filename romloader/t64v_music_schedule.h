#ifndef T64V_MUSIC_SCHEDULE_H
#define T64V_MUSIC_SCHEDULE_H

#include "t64v_music_catalog_m782.h"
#include "t64v_pcm_tempo.h"

typedef struct {
    T64VMusicEventReaderM788 tracks[T64V_MUSIC_TRACK_COUNT_M782];
    T64VPcmTempo tempo;
    uint64_t tick;
    uint64_t frame;
    uint8_t *working;
    size_t length;
    uint32_t active_tracks;
} T64VMusicSchedule;

typedef struct {
    T64VMusicEventM788 event;
    uint64_t frame;
    unsigned track;
} T64VMusicScheduledEvent;

/* Parse a fresh writable copy of the logical sequence. This copy belongs
 * to the schedule throughout playback, and its loop counters may change.
 * Rate is in sample frames per second. Tempo is in microseconds per quarter
 * note. State and the sequence buffer must be disjoint. */
int t64v_music_schedule_init(T64VMusicSchedule *schedule, uint8_t *working, size_t length,
                            unsigned rate, unsigned tempo_us);

/* Return 1 for an event, 0 after the last track ends, or a negative error.
 * Ties follow track index, then event order within the track. A tempo event
 * applies to subsequent intervals. All events, including loop and track
 * markers, are returned. On error the sequence copy, state and output
 * stay unchanged. Output must be disjoint from state and sequence data. */
int t64v_music_schedule_next(T64VMusicSchedule *schedule, T64VMusicScheduledEvent *out);

#endif
