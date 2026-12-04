#include "t64v_music_catalog_m782.h"
#include "t64v_board_buffers_internal.h"

/* Startup 800263e4 uses signed ADDIU with LUI 0x14, yielding
 * 0x13cc90, not 0x14cc90. The next B1 control block starts there. */
#define MUSIC_REGION_END 0x13cc90U
#define TABLE_BYTES (4U+8U*T64V_MUSIC_SEQUENCE_COUNT_M782)

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
/* Source 8002b470: FE FE is literal FE. Other FE forms read raw bytes
 * from marker_position - big_endian_distance, not recursively decoded
 * bytes. Cursor remains at the following command until replay drains. */
static int next_byte(const uint8_t *p,size_t n,T64VMusicTrackM782 *t,uint8_t *out)
{
    if(t->replay_remaining){
        if(t->replay_cursor>=n)return T64V_ROM_ERR_BOUND;
        *out=p[t->replay_cursor++];--t->replay_remaining;
        return 0;
    }
    if(t->cursor>=n)return T64V_ROM_ERR_BOUND;
    uint32_t marker=t->cursor;
    uint8_t v=p[t->cursor++];
    if(v!=0xfeU){*out=v;return 0;}
    if(t->cursor>=n)return T64V_ROM_ERR_BOUND;
    uint8_t high=p[t->cursor++];
    if(high==0xfeU){*out=0xfeU;return 0;}
    if(n-t->cursor<2U)return T64V_ROM_ERR_BOUND;
    uint32_t distance=((uint32_t)high<<8)|p[t->cursor++];
    uint32_t count=p[t->cursor++];
    /* Refuse zero-length or forward/out-of-sequence replay, instead of
     * reproducing the original unchecked underflow. */
    if(!count||!distance||distance>marker)return T64V_ROM_ERR_BOUND;
    t->replay_cursor=marker-distance;
    if(count>marker-t->replay_cursor)return T64V_ROM_ERR_BOUND;
    t->replay_remaining=count;
    *out=p[t->replay_cursor++];--t->replay_remaining;
    return 0;
}
static int read_delta(const uint8_t *data, size_t length, T64VMusicTrackM782 *track,
                      uint32_t *value)
{
    uint32_t delta = 0;
    for (unsigned i = 0; i < 4; ++i) {
        uint8_t byte;
        if (next_byte(data, length, track, &byte))
            return T64V_ROM_ERR_BOUND;
        delta = (delta << 7) | (byte & 0x7fU);
        if (!(byte & 0x80U)) {
            *value = delta;
            return 0;
        }
    }
    return T64V_ROM_ERR_BOUND;
}

int t64v_music_sequence_header_m782(const uint8_t *data,size_t length,
    T64VMusicSequenceM782 *out)
{
    const T64VBoardBuffer regions[]={{data,length},{out,sizeof(*out)}};
    if(!data||!out||!t64v_board_buffers_disjoint(regions,2))return T64V_ROM_ERR_PARAM;
    if(length<T64V_MUSIC_HEADER_M782||length>T64V_MUSIC_BUFFER_M782)return T64V_ROM_ERR_BOUND;
    T64VMusicSequenceM782 result={0};
    result.length=(uint32_t)length;
    result.division=be32(data+64);
    if(!result.division||result.division>0x7fffU)return T64V_ROM_ERR_BOUND;
    for(unsigned i=0;i<T64V_MUSIC_TRACK_COUNT_M782;i++){
        uint32_t offset=be32(data+4U*i);
        if(!offset)continue;
        if(offset<T64V_MUSIC_HEADER_M782||offset>=length)return T64V_ROM_ERR_BOUND;
        T64VMusicTrackM782 *t=&result.tracks[i];
        t->offset=t->cursor=offset;
        result.track_mask|=1U<<i;
        if (read_delta(data, length, t, &t->first_delta))
            return T64V_ROM_ERR_BOUND;
    }
    if(!result.track_mask)return T64V_ROM_ERR_BOUND;
    *out=result;
    return 0;
}
typedef struct {
    uint32_t rom_offset, length;
} SequenceRange;

static int read_sequence_ranges(T64VRom *rom, SequenceRange *ranges)
{
    uint8_t table[TABLE_BYTES];
    int rc = t64v_rom_read(rom, T64V_MUSIC_TABLE_M782, table, sizeof table);
    if (rc)
        return rc;
    if (table[0] != 'S' || table[1] != '1' || table[2] != 0 ||
        table[3] != T64V_MUSIC_SEQUENCE_COUNT_M782)
        return T64V_ROM_ERR_BOUND;

    uint32_t end = TABLE_BYTES;
    for (unsigned i = 0; i < T64V_MUSIC_SEQUENCE_COUNT_M782; ++i) {
        uint32_t offset = be32(table + 4U + 8U * i);
        uint32_t length = be32(table + 8U + 8U * i);
        if ((offset & 1U) || offset < end || length < T64V_MUSIC_HEADER_M782 ||
            length > T64V_MUSIC_BUFFER_M782)
            return T64V_ROM_ERR_BOUND;
        uint32_t padded = length + (length & 1U);
        const uint32_t limit = MUSIC_REGION_END - T64V_MUSIC_TABLE_M782;
        if (offset > limit || padded > limit - offset)
            return T64V_ROM_ERR_BOUND;
        end = offset + padded;
        ranges[i] = (SequenceRange){T64V_MUSIC_TABLE_M782 + offset, length};
    }
    return 0;
}

int t64v_rom_music_catalog_m782(T64VRom *rom, T64VMusicCatalogM782 *out)
{
    if (!rom || !out)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {{rom, sizeof *rom}, {rom->cache, rom->cache_size}, {out, sizeof *out}};
    if (!t64v_board_buffers_disjoint(regions, 3))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    SequenceRange ranges[T64V_MUSIC_SEQUENCE_COUNT_M782];
    int rc = read_sequence_ranges(rom, ranges);
    if (rc)
        return rc;
    uint8_t sequence[T64V_MUSIC_BUFFER_M782];
    T64VMusicCatalogM782 result = {.count = T64V_MUSIC_SEQUENCE_COUNT_M782};
    for (unsigned i = 0; i < result.count; ++i) {
        const SequenceRange range = ranges[i];
        uint32_t padded = range.length + (range.length & 1U);
        /* Parse only the logical sequence. Padding is never a track byte. */
        rc = t64v_rom_read(rom, range.rom_offset, sequence, padded);
        if (rc)
            return rc;
        T64VMusicSequenceM782 *entry = &result.sequences[i];
        rc = t64v_music_sequence_header_m782(sequence, range.length, entry);
        if (rc)
            return rc;
        entry->rom_offset = range.rom_offset;
        entry->transfer_bytes = padded;
    }
    *out = result;
    return 0;
}

int t64v_rom_music_sequence_read_m782(T64VRom *rom, unsigned index, uint8_t *working,
                                      size_t capacity, size_t *length)
{
    if (!rom || index >= T64V_MUSIC_SEQUENCE_COUNT_M782)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {working, capacity}, {length, sizeof *length},
    };
    if (!working || !t64v_board_buffers_disjoint(regions, 4))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    SequenceRange ranges[T64V_MUSIC_SEQUENCE_COUNT_M782];
    int rc = read_sequence_ranges(rom, ranges);
    if (rc)
        return rc;
    const SequenceRange range = ranges[index];
    if (capacity < range.length)
        return T64V_ROM_ERR_BOUND;
    rc = t64v_rom_read(rom, range.rom_offset, working, range.length);
    if (!rc)
        *length = range.length;
    return rc;
}

static int track_position_valid(const T64VMusicTrackM782 *track, size_t length)
{
    if (track->offset < T64V_MUSIC_HEADER_M782 || track->offset >= length ||
        track->cursor < track->offset || track->cursor > length ||
        track->replay_cursor > track->cursor)
        return 0;
    /* The compressed cursor is past the four-byte replay marker.
     * Any remaining source bytes must precede that marker. */
    return !track->replay_remaining ||
           (track->replay_cursor <= track->cursor - 4 &&
            track->replay_remaining <= UINT8_MAX &&
            track->replay_remaining <= track->cursor - 4 - track->replay_cursor);
}

int t64v_music_event_reader_init_m788(const T64VMusicSequenceM782 *sequence,
    unsigned track_index, T64VMusicEventReaderM788 *reader)
{
    const T64VBoardBuffer regions[] = {{sequence, sizeof *sequence}, {reader, sizeof *reader}};
    if (track_index >= T64V_MUSIC_TRACK_COUNT_M782 ||
        !t64v_board_buffers_disjoint(regions, 2))
        return T64V_ROM_ERR_PARAM;

    const T64VMusicTrackM782 *track = &sequence->tracks[track_index];
    if (sequence->length > T64V_MUSIC_BUFFER_M782 ||
        !(sequence->track_mask & (1U << track_index)) ||
        !track_position_valid(track, sequence->length) || track->first_delta > 0xfffffffU)
        return T64V_ROM_ERR_BOUND;

    *reader = (T64VMusicEventReaderM788){
        .bytes = *track, .next_tick = track->first_delta, .length = sequence->length,
    };
    return 0;
}

static int read_channel_event(const uint8_t *data, size_t length,
    T64VMusicEventReaderM788 *reader, uint8_t first, T64VMusicEventM788 *event)
{
    T64VMusicTrackM782 *track = &reader->bytes;
    if (first & 0x80U) {
        reader->running_status = first;
        if (next_byte(data, length, track, &first))
            return T64V_ROM_ERR_BOUND;
    }
    uint8_t status = reader->running_status;
    if (status < 0x80U || status >= 0xf0U || first >= 0x80U)
        return T64V_ROM_ERR_BOUND;

    event->kind = T64V_MUSIC_EVENT_CHANNEL_M788;
    event->status = status;
    event->data1 = first;
    unsigned message = status >> 4;
    if (message != 0xc && message != 0xd) {
        if (next_byte(data, length, track, &event->data2) || event->data2 >= 0x80U)
            return T64V_ROM_ERR_BOUND;
        if (message == 9 && read_delta(data, length, track, &event->duration_ticks))
            return T64V_ROM_ERR_BOUND;
    }
    return 0;
}

static int read_meta_event(const uint8_t *data, size_t length,
    T64VMusicEventReaderM788 *reader, T64VMusicEventM788 *event)
{
    T64VMusicTrackM782 *track = &reader->bytes;
    uint8_t type;
    if (next_byte(data, length, track, &type))
        return T64V_ROM_ERR_BOUND;
    reader->running_status = 0;

    switch (type) {
    case 0x51:
        event->kind = T64V_MUSIC_EVENT_TEMPO_M788;
        for (unsigned i = 0; i < 3; ++i) {
            uint8_t byte;
            if (next_byte(data, length, track, &byte))
                return T64V_ROM_ERR_BOUND;
            event->tempo_us = (event->tempo_us << 8) | byte;
        }
        return event->tempo_us ? 0 : T64V_ROM_ERR_BOUND;
    case 0x2e: {
        uint8_t reserved;
        event->kind = T64V_MUSIC_EVENT_LOOP_START_M788;
        if (next_byte(data, length, track, &event->loop_id) ||
            next_byte(data, length, track, &reserved))
            return T64V_ROM_ERR_BOUND;
        return 0;
    }
    case 0x2d: {
        /* This record's count and distance are raw bytes. Its target is
         * relative to the end of those six bytes. */
        if (track->replay_remaining || length - track->cursor < 6)
            return T64V_ROM_ERR_BOUND;
        const uint8_t *record = data + track->cursor;
        uint32_t distance = be32(record + 2);
        track->cursor += 6;
        if (distance <= 8 || distance > track->cursor - track->offset)
            return T64V_ROM_ERR_BOUND;
        event->kind = T64V_MUSIC_EVENT_LOOP_END_M788;
        event->loop_count = record[0];
        event->loop_remaining = record[1];
        event->loop_target = track->cursor - distance;
        return 0;
    }
    case 0x2f:
        event->kind = T64V_MUSIC_EVENT_TRACK_END_M788;
        reader->ended = 1;
        return 0;
    default:
        return T64V_ROM_ERR_BOUND;
    }
}

static int read_event(const uint8_t *data, uint8_t *working, size_t length,
    T64VMusicEventReaderM788 *reader, T64VMusicEventM788 *event)
{
    const T64VBoardBuffer regions[] = {
        {data, length}, {reader, sizeof *reader}, {event, sizeof *event},
    };
    if (!data || !t64v_board_buffers_disjoint(regions, 3))
        return T64V_ROM_ERR_PARAM;
    if (length != reader->length || length > T64V_MUSIC_BUFFER_M782 ||
        !track_position_valid(&reader->bytes, length))
        return T64V_ROM_ERR_BOUND;
    if (reader->ended)
        return 0;

    T64VMusicEventReaderM788 next = *reader;
    T64VMusicEventM788 decoded = {.tick = next.next_tick};
    uint8_t first;
    if (next_byte(data, length, &next.bytes, &first))
        return T64V_ROM_ERR_BOUND;
    int rc = first == 0xffU ? read_meta_event(data, length, &next, &decoded) :
                             read_channel_event(data, length, &next, first, &decoded);
    if (rc)
        return rc;
    uint8_t *loop_counter = NULL;
    if (working && decoded.kind == T64V_MUSIC_EVENT_LOOP_END_M788) {
        /* The cursor is just past the raw count pair and four-byte distance. */
        loop_counter = working + next.bytes.cursor - 5;
        if (decoded.loop_remaining) {
            if (decoded.loop_remaining != UINT8_MAX)
                *loop_counter = decoded.loop_remaining - 1;
            next.bytes.cursor = decoded.loop_target;
            next.bytes.replay_cursor = 0;
        } else {
            *loop_counter = decoded.loop_count;
        }
    }
    if (!next.ended) {
        uint32_t delta;
        if (read_delta(data, length, &next.bytes, &delta) || delta > UINT64_MAX - next.next_tick) {
            if (loop_counter)
                *loop_counter = decoded.loop_remaining;
            return T64V_ROM_ERR_BOUND;
        }
        next.next_tick += delta;
    }
    *reader = next;
    *event = decoded;
    return 1;
}

int t64v_music_event_next_m788(const uint8_t *data, size_t length,
    T64VMusicEventReaderM788 *reader, T64VMusicEventM788 *event)
{
    return read_event(data, NULL, length, reader, event);
}

int t64v_music_event_next_playback_m789(uint8_t *working, size_t length,
    T64VMusicEventReaderM788 *reader, T64VMusicEventM788 *event)
{
    return read_event(working, working, length, reader, event);
}
