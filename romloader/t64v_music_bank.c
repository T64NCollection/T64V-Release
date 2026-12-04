#include "t64v_music_bank.h"
#include "t64v_board_buffers_internal.h"

typedef struct {
    uint32_t control, samples, sample_limit;
} BankRegion;

static const BankRegion regions[T64V_MUSIC_BANK_COUNT] = {
    {0x4efb0U, 0x522a0U, 0x137420U},
    {0x13cc90U, 0x13de70U, T64V_ROM_SIZE},
};

static uint16_t read_u16(const uint8_t *p)
{
    return ((uint16_t)p[0] << 8) | p[1];
}

static uint32_t read_u32(const uint8_t *p)
{
    return ((uint32_t)read_u16(p) << 16) | read_u16(p + 2);
}

static int fits(size_t length, uint32_t offset, size_t size)
{
    return offset <= length && size <= length - offset;
}

static int record_fits(size_t length, uint32_t offset, size_t size)
{
    return offset >= 8 && !(offset & 3U) && fits(length, offset, size);
}

int t64v_music_bank_parse(const uint8_t *control, size_t length, unsigned index,
                          T64VMusicBank *bank)
{
    const T64VBoardBuffer buffers[] = {{control, length}, {bank, sizeof *bank}};
    if (!control || index >= T64V_MUSIC_BANK_COUNT ||
        !t64v_board_buffers_disjoint(buffers, 2))
        return T64V_ROM_ERR_PARAM;
    const BankRegion region = regions[index];
    if (length != region.samples - region.control || read_u16(control) != 0x4231 ||
        read_u16(control + 2) != 1)
        return T64V_ROM_ERR_BOUND;

    uint32_t offset = read_u32(control + 4);
    if (!record_fits(length, offset, 12))
        return T64V_ROM_ERR_BOUND;
    const uint8_t *record = control + offset;
    unsigned count = read_u16(record);
    unsigned rate = read_u32(record + 4);
    if (record[2] || !count || count > 128 || !rate || rate > 48000 ||
        !fits(length, offset + 12, 4U * count))
        return T64V_ROM_ERR_BOUND;

    *bank = (T64VMusicBank){.control = control, .length = length, .index = index,
                           .program_count = count, .sample_rate = rate, .bank_offset = offset};
    return 0;
}

int t64v_rom_music_bank_read(T64VRom *rom, unsigned index, uint8_t *control,
                            size_t capacity, T64VMusicBank *bank)
{
    if (!rom || index >= T64V_MUSIC_BANK_COUNT)
        return T64V_ROM_ERR_PARAM;
    const BankRegion region = regions[index];
    size_t length = region.samples - region.control;
    const T64VBoardBuffer buffers[] = {
        {rom, sizeof *rom}, {rom->cache, rom->cache_size}, {control, length}, {bank, sizeof *bank},
    };
    if (capacity < length || !t64v_board_buffers_disjoint(buffers, 4))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    int rc = t64v_rom_read(rom, region.control, control, length);
    return rc ? rc : t64v_music_bank_parse(control, length, index, bank);
}

static int lookup_program(const T64VMusicBank *bank, unsigned ordinal, T64VMusicProgram *program)
{
    size_t length = bank->length;
    if (!bank->control || bank->index >= T64V_MUSIC_BANK_COUNT ||
        length != regions[bank->index].samples - regions[bank->index].control ||
        bank->program_count > 128 || ordinal >= bank->program_count ||
        !record_fits(length, bank->bank_offset, 12U + 4U * bank->program_count))
        return T64V_ROM_ERR_BOUND;
    uint32_t offset = read_u32(bank->control + bank->bank_offset + 12 + 4U * ordinal);
    if (!offset)
        return 0;
    if (!record_fits(length, offset, 16))
        return T64V_ROM_ERR_BOUND;
    const uint8_t *record = bank->control + offset;
    unsigned count = read_u16(record + 14);
    if (record[3] || count > INT16_MAX || !fits(length, offset + 16, 4U * count))
        return T64V_ROM_ERR_BOUND;
    int bend = read_u16(record + 12);
    if (bend > INT16_MAX)
        bend -= 65536;
    *program = (T64VMusicProgram){.control_offset = offset, .sound_count = count,
                                  .volume = record[0], .pan = record[1], .priority = record[2],
                                  .bend_cents = (int16_t)bend,
                                  .vibrato = {record[8], record[9], record[10], record[11]}};
    return 1;
}

static int sound_output_disjoint(const T64VMusicBank *bank, const void *out, size_t out_size)
{
    if (!bank)
        return 0;
    const T64VBoardBuffer buffers[] = {
        {bank, sizeof *bank}, {bank->control, bank->length}, {out, out_size},
    };
    return t64v_board_buffers_disjoint(buffers, 3);
}

int t64v_music_bank_program(const T64VMusicBank *bank, unsigned program, T64VMusicProgram *out)
{
    if (!sound_output_disjoint(bank, out, sizeof *out))
        return T64V_ROM_ERR_PARAM;
    return lookup_program(bank, program, out);
}

static const uint8_t *lookup_keymap(const T64VMusicBank *bank,
    const T64VMusicProgram *program, unsigned sound, uint32_t *sound_offset)
{
    const uint8_t *control = bank->control;
    uint32_t offset = read_u32(control + program->control_offset + 16 + 4U * sound);
    if (!record_fits(bank->length, offset, 16) || control[offset + 14])
        return NULL;
    uint32_t keymap = read_u32(control + offset + 4);
    if (!record_fits(bank->length, keymap, 6))
        return NULL;
    const uint8_t *key = control + keymap;
    if (key[0] > key[1] || key[1] > 127 || key[2] > key[3] || key[3] > 127 || key[4] > 127)
        return NULL;
    *sound_offset = offset;
    return key;
}

static int describe_sound(const T64VMusicBank *bank, uint32_t offset,
                          const uint8_t *key, T64VMusicSound *out)
{
    const uint8_t *data = bank->control;
    size_t length = bank->length;
    const uint8_t *record = data + offset;
    T64VMusicSound next = {
        .sound_offset = offset, .envelope_offset = read_u32(record),
        .keymap_offset = read_u32(record + 4), .wave_offset = read_u32(record + 8),
        .pan = record[12], .volume = record[13],
    };
    if (!record_fits(length, next.envelope_offset, 16) ||
        !record_fits(length, next.wave_offset, 20))
        return T64V_ROM_ERR_BOUND;

    next.velocity_min = key[0];
    next.velocity_max = key[1];
    next.key_min = key[2];
    next.key_max = key[3];
    next.key_base = key[4];
    next.detune_cents = key[5] < 128 ? key[5] : (int)key[5] - 256;

    const uint8_t *wave = data + next.wave_offset;
    const BankRegion region = regions[bank->index];
    uint32_t relative = read_u32(wave);
    next.sample_bytes = read_u32(wave + 4);
    /* Both native banks use 9-byte ADPCM frames. Some waves include
     * a final alignment byte, which contributes no decoded frames. */
    if (wave[8] || wave[9] || (relative & 1U) || next.sample_bytes < 9 ||
        next.sample_bytes % 9 > 1 ||
        !fits(region.sample_limit - region.samples, relative, next.sample_bytes))
        return T64V_ROM_ERR_BOUND;
    next.sample_offset = region.samples + relative;
    next.sample_frames = next.sample_bytes / 9 * 16;

    next.book_offset = read_u32(wave + 16);
    if (!record_fits(length, next.book_offset, 8))
        return T64V_ROM_ERR_BOUND;
    next.book_order = read_u32(data + next.book_offset);
    next.book_predictors = read_u32(data + next.book_offset + 4);
    if (!next.book_order || next.book_order > 8 || !next.book_predictors ||
        next.book_predictors > 16 ||
        !fits(length, next.book_offset + 8, 16U * next.book_order * next.book_predictors))
        return T64V_ROM_ERR_BOUND;

    next.loop_offset = read_u32(wave + 12);
    if (next.loop_offset) {
        /* Three 32-bit fields followed by 16 signed history samples. */
        if (!record_fits(length, next.loop_offset, 44))
            return T64V_ROM_ERR_BOUND;
        const uint8_t *loop = data + next.loop_offset;
        next.loop_start = read_u32(loop);
        next.loop_end = read_u32(loop + 4);
        next.loop_count = read_u32(loop + 8);
        if (next.loop_start >= next.loop_end || next.loop_end > next.sample_frames)
            return T64V_ROM_ERR_BOUND;
    }
    *out = next;
    return 1;
}

int t64v_music_bank_sound(const T64VMusicBank *bank, unsigned program,
                          unsigned sound, T64VMusicSound *out)
{
    if (!sound_output_disjoint(bank, out, sizeof *out))
        return T64V_ROM_ERR_PARAM;
    T64VMusicProgram instrument;
    int rc = lookup_program(bank, program, &instrument);
    if (rc <= 0)
        return rc;
    if (sound >= instrument.sound_count)
        return T64V_ROM_ERR_BOUND;

    uint32_t offset;
    const uint8_t *key = lookup_keymap(bank, &instrument, sound, &offset);
    return key ? describe_sound(bank, offset, key, out) : T64V_ROM_ERR_BOUND;
}

int t64v_music_bank_select_sound(const T64VMusicBank *bank, unsigned program,
                                 unsigned note, unsigned velocity, T64VMusicSound *out)
{
    if (note > 127 || velocity > 127 || !sound_output_disjoint(bank, out, sizeof *out))
        return T64V_ROM_ERR_PARAM;
    T64VMusicProgram instrument;
    int rc = lookup_program(bank, program, &instrument);
    if (rc <= 0)
        return rc;

    unsigned first = 0;
    unsigned end = instrument.sound_count;
    while (first < end) {
        /* The source uses an inclusive, one-based range and rounds the
         * midpoint down. Preserve its choice for overlapping key maps. */
        unsigned middle = first + (end - first - 1) / 2;
        uint32_t offset;
        const uint8_t *key = lookup_keymap(bank, &instrument, middle, &offset);
        if (!key)
            return T64V_ROM_ERR_BOUND;
        if (note < key[2] || (note <= key[3] && velocity < key[0]))
            end = middle;
        else if (note > key[3] || velocity > key[1])
            first = middle + 1;
        else
            return describe_sound(bank, offset, key, out);
    }
    return 0;
}

int t64v_music_bank_envelope(const T64VMusicBank *bank, uint32_t offset, T64VMusicEnvelope *out)
{
    if (!sound_output_disjoint(bank, out, sizeof *out))
        return T64V_ROM_ERR_PARAM;
    if (!bank->control || !record_fits(bank->length, offset, 16))
        return T64V_ROM_ERR_BOUND;

    const uint8_t *record = bank->control + offset;
    T64VMusicEnvelope next = {
        .attack_us = read_u32(record), .decay_us = read_u32(record + 4),
        .release_us = read_u32(record + 8), .attack_level = record[12], .decay_level = record[13],
    };
    if (next.attack_us > INT32_MAX || next.decay_us > INT32_MAX || next.release_us > INT32_MAX ||
        next.attack_level > 127 || next.decay_level > 127)
        return T64V_ROM_ERR_BOUND;
    *out = next;
    return 0;
}
