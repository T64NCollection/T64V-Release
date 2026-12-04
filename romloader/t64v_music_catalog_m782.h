#ifndef T64V_MUSIC_CATALOG_M782_H
#define T64V_MUSIC_CATALOG_M782_H
#include "t64v_rom_reader.h"

/* Original startup reads the S1 descriptor table at this ROM offset.
 * The initial player allocates a 4096-byte sequence transfer buffer.
 * No sequence bytes, wave data, or instrument samples are embedded. */
enum {
    T64V_MUSIC_TABLE_M782 = 0x137420,
    T64V_MUSIC_SEQUENCE_COUNT_M782 = 14,
    T64V_MUSIC_TRACK_COUNT_M782 = 16,
    T64V_MUSIC_BUFFER_M782 = 4096,
    T64V_MUSIC_HEADER_M782 = 68,
};
typedef struct {
    uint32_t offset;            /* original track offset, zero if absent */
    uint32_t cursor;            /* compressed input position after first delta */
    uint32_t replay_cursor;     /* current raw back-reference read position */
    uint32_t replay_remaining;  /* remaining raw bytes in back-reference */
    uint32_t first_delta;       /* initial variable-length tick delay */
} T64VMusicTrackM782;
typedef struct {
    uint32_t rom_offset;
    uint32_t length;
    uint32_t transfer_bytes;    /* original PI transfer rounds odd lengths */
    uint32_t division;          /* ticks per quarter note */
    uint32_t track_mask;
    T64VMusicTrackM782 tracks[T64V_MUSIC_TRACK_COUNT_M782];
} T64VMusicSequenceM782;
typedef struct {
    uint32_t count;
    T64VMusicSequenceM782 sequences[T64V_MUSIC_SEQUENCE_COUNT_M782];
} T64VMusicCatalogM782;

/* Parse a bounded logical sequence, stopping after each track's first
 * delta. This is not a full compressed MIDI event decoder or playback.
 * The pure parser leaves rom_offset/transfer_bytes zero.
 * Output is committed only on success. Input/output must not overlap. */
int t64v_music_sequence_header_m782(const uint8_t *data, size_t length,
    T64VMusicSequenceM782 *out);
/* Read only from an authenticated owner ROM, in canonical byte order.
 * All 14 descriptors and initial track states are validated before
 * publishing a catalog. ROM I/O diagnostic counters may advance. */
int t64v_rom_music_catalog_m782(T64VRom *rom, T64VMusicCatalogM782 *out);

/* Copy one logical sequence by ordinal after validating the table and
 * its ranges. The player validates the selected sequence header before
 * playback. The buffer can change on I/O failure. Length is published
 * only on success, and the buffers must be disjoint. */
int t64v_rom_music_sequence_read_m782(T64VRom *rom, unsigned index, uint8_t *working,
                                      size_t capacity, size_t *length);

typedef enum {
    T64V_MUSIC_EVENT_CHANNEL_M788 = 1,
    T64V_MUSIC_EVENT_TEMPO_M788,
    T64V_MUSIC_EVENT_LOOP_START_M788,
    T64V_MUSIC_EVENT_LOOP_END_M788,
    T64V_MUSIC_EVENT_TRACK_END_M788,
} T64VMusicEventKindM788;

typedef struct {
    uint64_t tick;
    T64VMusicEventKindM788 kind;
    uint32_t duration_ticks; /* note-on duration from the stream */
    uint32_t tempo_us;       /* microseconds per quarter note */
    uint32_t loop_target;    /* logical byte offset of the loop destination */
    uint8_t status, data1, data2; /* channel event bytes */
    uint8_t loop_id;         /* loop-start record */
    uint8_t loop_count, loop_remaining; /* loop-end record as stored */
} T64VMusicEventM788;

typedef struct {
    T64VMusicTrackM782 bytes;
    uint64_t next_tick;
    uint32_t length;
    uint8_t running_status;
    uint8_t ended;
} T64VMusicEventReaderM788;

/* Initialize one track from the parsed sequence header. Keep the original
 * sequence bytes immutable and pass the same logical buffer to each call. */
int t64v_music_event_reader_init_m788(const T64VMusicSequenceM782 *sequence,
    unsigned track_index, T64VMusicEventReaderM788 *reader);
/* Read one event in linear order. Loop records expose their target and
 * counts for a player. The reader advances past them once. Return 1 for
 * an event, 0 after track end, or a negative error. Reader and output are
 * unchanged on error and after track end. Buffers must be disjoint. */
int t64v_music_event_next_m788(const uint8_t *data, size_t length,
    T64VMusicEventReaderM788 *reader, T64VMusicEventM788 *event);

/* Read and follow loop commands in a writable, playback-owned copy of the
 * logical sequence. Initialize each track from that copy's parsed header.
 * Its raw loop counters belong to this playback instance. 255 loops until
 * the caller stops playback. A finite count falls through at zero and is
 * then reloaded for the next visit. Each call still returns one event.
 * The copy, reader and output are unchanged on error or after track end. */
int t64v_music_event_next_playback_m789(uint8_t *working, size_t length,
    T64VMusicEventReaderM788 *reader, T64VMusicEventM788 *event);
#endif
