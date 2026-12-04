#include "t64v_music_player.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_music_gain_internal.h"

#include <math.h>
#include <string.h>

enum {
    SYNTH_RATE = 44100,
    SYNTH_REPLACEMENT_FADE = 448,
    SYNTH_REPLACEMENT_DELAY = 512,
    VIBRATO_SINE = 128,
    VIBRATO_DELAY_UNIT_US = 16384,
    VIBRATO_UPDATE_US = 16000,
    USEC_PER_SEC = 1000000,
    DETACHED_CHANNEL = 16,
};

static unsigned midi_level(unsigned value)
{
    return value > 127 ? 127 : value;
}

static uint8_t voice_pan(const T64VMusicPlayerVoice *slot, unsigned channel_pan)
{
    unsigned sum = slot->sample.sound.pan + channel_pan;
    return sum <= 64 ? 0 : (uint8_t)midi_level(sum - 64);
}

static int initial_program(const T64VMusicBank *bank, T64VMusicProgram *instrument)
{
    for (unsigned program = 0; program < bank->program_count; ++program) {
        int rc = t64v_music_bank_program(bank, program, instrument);
        if (rc)
            return rc < 0 ? rc : (int)program;
    }
    return T64V_ROM_ERR_BOUND;
}

static void bind_sequence(T64VMusicPlayer *player, const T64VMusicSchedule *schedule,
                          unsigned program, const T64VMusicProgram *instrument)
{
    player->schedule = *schedule;
    player->tempo = schedule->tempo;
    player->tick = 0;
    player->tick_frame = schedule->frame;
    player->has_event = 0;
    player->sequence_done = 0;
    memset(player->programs, (int)program, sizeof player->programs);
    memset(player->sustain, 0, sizeof player->sustain);
    memset(player->bends, 0, sizeof player->bends);
    memset(player->volume, (int)midi_level(instrument->volume), sizeof player->volume);
    memset(player->pan, (int)midi_level(instrument->pan), sizeof player->pan);
    memset(player->priority, (int)midi_level(instrument->priority), sizeof player->priority);
    for (size_t i = 0; i < sizeof player->programs; ++i)
        player->vibrato[i] = instrument->vibrato;
}

int t64v_music_player_init(T64VMusicPlayer *player, T64VRom *rom, const T64VMusicBank *bank,
                           uint8_t *sequence, size_t length, unsigned rate, unsigned tempo_us)
{
    if (!rom || !bank || !bank->control || bank->index != T64V_MUSIC_BANK_SEQUENCE)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer buffers[] = {
        {player, sizeof *player}, {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {bank, sizeof *bank}, {bank->control, bank->length}, {sequence, length},
    };
    if (!sequence || !t64v_board_buffers_disjoint(buffers, 6))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    T64VMusicProgram instrument;
    int program = initial_program(bank, &instrument);
    if (program < 0)
        return program;

    T64VMusicSchedule schedule;
    int rc = t64v_music_schedule_init(&schedule, sequence, length, rate, tempo_us);
    if (rc)
        return rc;
    memset(player, 0, sizeof *player);
    player->rom = rom;
    player->bank = bank;
    player->master_gain = T64V_MUSIC_MASTER_MAX;
    bind_sequence(player, &schedule, (unsigned)program, &instrument);
    return 0;
}

static void release_voice(T64VMusicPlayer *player, size_t index)
{
    T64VMusicPlayerVoice *slot = &player->voices[index];
    if (slot->active && !slot->releasing) {
        t64v_pcm_mix_set_gains(&player->mix[index], 0, 0, slot->release_frames);
        slot->attacking = 0;
        slot->releasing = 1;
        if (!slot->release_frames)
            slot->active = 0;
    }
}

static void note_off(T64VMusicPlayer *player, size_t index)
{
    T64VMusicPlayerVoice *slot = &player->voices[index];
    if (!slot->active || slot->releasing)
        return;
    if (player->sustain[slot->channel])
        slot->sustained = 1;
    else
        release_voice(player, index);
}

static void set_sustain(T64VMusicPlayer *player, unsigned channel, unsigned value)
{
    player->sustain[channel] = value >= 64;
    if (player->sustain[channel])
        return;
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        T64VMusicPlayerVoice *slot = &player->voices[i];
        if (!slot->effect && slot->channel == channel && slot->sustained)
            release_voice(player, i);
    }
}

static int bend_channel(T64VMusicPlayer *player, unsigned channel, unsigned value)
{
    T64VMusicProgram program = {0};
    int rc = t64v_music_bank_program(player->bank, player->programs[channel], &program);
    if (rc < 0)
        return rc;
    /* The original truncates the signed cent offset toward zero. */
    int cents = ((int)value - 8192) * program.bend_cents / 8192;
    uint32_t steps[T64V_PCM_MIX_MAX_PANNED_VOICES] = {0};
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        const T64VMusicPlayerVoice *slot = &player->voices[i];
        if (slot->active && !slot->effect && slot->channel == channel && !player->handoffs[i].frame) {
            steps[i] = t64v_music_voice_bent_step(&slot->voice, cents + slot->vibrato.cents);
            if (!steps[i])
                return T64V_ROM_ERR_BOUND;
        }
    }
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        if (steps[i])
            player->voices[i].voice.step = steps[i];
    }
    player->bends[channel] = cents;
    return 0;
}

/* Carry fractional frames across updates so the vibrato clock does not
 * drift when its millisecond interval falls between output samples. */
static int schedule_vibrato(T64VMusicVibratoState *state, uint64_t frame,
                            unsigned usec, unsigned rate)
{
    uint64_t scaled = (uint64_t)usec * rate + state->fraction;
    uint64_t elapsed = scaled / USEC_PER_SEC;
    if (elapsed > UINT64_MAX - frame)
        return T64V_ROM_ERR_BOUND;
    state->next_frame = frame + elapsed;
    state->fraction = (unsigned)(scaled % USEC_PER_SEC);
    return 0;
}

static int start_vibrato(T64VMusicPlayer *player, T64VMusicPlayerVoice *slot, unsigned channel)
{
    const T64VMusicVibrato *settings = &player->vibrato[channel];
    slot->vibrato = (T64VMusicVibratoState){0};
    if (settings->type != VIBRATO_SINE || !settings->delay)
        return 0;

    /* The bank encodes the peak cents exponentially. Decode it with
     * single-precision products before quantizing each pitch update. */
    float depth = 1.0f, base = 1.030993f;
    for (unsigned n = settings->depth; n; n >>= 1) {
        if (n & 1U)
            depth *= base;
        base *= base;
    }
    slot->vibrato = (T64VMusicVibratoState){
        .period = (uint16_t)(259U - settings->rate),
        .depth_cents = depth,
        .fraction = USEC_PER_SEC / 2,
    };
    return schedule_vibrato(&slot->vibrato, player->frame,
                            settings->delay * VIBRATO_DELAY_UNIT_US, player->tempo.rate);
}

static int update_vibrato(T64VMusicPlayer *player, T64VMusicPlayerVoice *slot, uint64_t *boundary)
{
    T64VMusicVibratoState *vibrato = &slot->vibrato;
    if (!vibrato->next_frame)
        return 0;
    if (vibrato->next_frame == player->frame) {
        unsigned phase = vibrato->phase + 1U;
        if (phase == vibrato->period)
            phase = 0;
        float turn = (float)phase / vibrato->period;
        int cents = (int)(sinf((float)(turn * 6.2831853)) * vibrato->depth_cents);
        uint32_t step = t64v_music_voice_bent_step(&slot->voice, player->bends[slot->channel] + cents);
        if (!step)
            return T64V_ROM_ERR_BOUND;
        int rc = schedule_vibrato(vibrato, player->frame, VIBRATO_UPDATE_US, player->tempo.rate);
        if (rc)
            return rc;
        vibrato->phase = (uint16_t)phase;
        vibrato->cents = (int16_t)cents;
        slot->voice.step = step;
    }
    if (vibrato->next_frame < *boundary)
        *boundary = vibrato->next_frame;
    return 0;
}

static unsigned envelope_frames(uint32_t microseconds, unsigned rate)
{
    return (unsigned)(((uint64_t)microseconds * rate + USEC_PER_SEC / 2) / USEC_PER_SEC);
}

static void set_envelope_gain(T64VMusicPlayer *player, size_t index, unsigned frames)
{
    const T64VMusicPlayerVoice *slot = &player->voices[index];
    unsigned level = slot->attacking ? slot->attack_level : slot->decay_level;
    unsigned target = t64v_music_note_gain(slot->velocity, level, slot->volume,
                                          midi_level(slot->sample.sound.volume), player->master_gain);
    unsigned gain = t64v_music_synth_gain(target);
    t64v_pcm_mix_set_gains(&player->mix[index], gain, gain, frames);
}

static void retarget_envelope_gain(T64VMusicPlayer *player, size_t index)
{
    unsigned frames = player->mix[index].ramp_remaining;
    if (!frames)
        frames = envelope_frames(1000, player->tempo.rate);
    set_envelope_gain(player, index, frames);
}

static void begin_decay(T64VMusicPlayer *player, size_t index)
{
    T64VMusicPlayerVoice *slot = &player->voices[index];
    slot->attacking = 0;
    set_envelope_gain(player, index, slot->decay_frames);
}

static void finish_attack(T64VMusicPlayer *player, size_t index)
{
    const T64VMusicPlayerVoice *slot = &player->voices[index];
    if (slot->active && slot->attacking && !player->mix[index].ramp_remaining)
        begin_decay(player, index);
}

int t64v_music_player_set_master_gain(T64VMusicPlayer *player, unsigned gain)
{
    if (!player || !player->rom || gain > T64V_MUSIC_MASTER_MAX || player->block_frames)
        return T64V_ROM_ERR_PARAM;
    if (player->master_gain == gain)
        return 0;

    /* At an attack boundary the decay target is already due. Settle
     * that transition before retargeting so the attack never repeats. */
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i)
        finish_attack(player, i);
    player->master_gain = gain;
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        const T64VMusicPlayerVoice *slot = &player->voices[i];
        if (slot->active && !slot->releasing)
            retarget_envelope_gain(player, i);
    }
    return 0;
}

static void start_envelope(T64VMusicPlayer *player, size_t index, const T64VMusicEnvelope *envelope,
                           unsigned velocity)
{
    T64VMusicPlayerVoice *slot = &player->voices[index];
    T64VPcmMixVoice *mix = &player->mix[index];
    unsigned rate = player->tempo.rate;
    slot->velocity = (uint8_t)velocity;
    slot->attack_level = envelope->attack_level;
    slot->decay_level = envelope->decay_level;
    slot->decay_frames = envelope_frames(envelope->decay_us, rate);
    slot->release_frames = envelope_frames(envelope->release_us, rate);

    unsigned attack = envelope_frames(envelope->attack_us, rate);
    memset(mix, 0, sizeof *mix);
    slot->attacking = 1;
    set_envelope_gain(player, index, attack);
    if (!attack)
        begin_decay(player, index);
}

static void control_mix(T64VMusicPlayer *player, unsigned channel, unsigned control, uint8_t value)
{
    if (control == 7)
        player->volume[channel] = value;
    else
        player->pan[channel] = value;
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        T64VMusicPlayerVoice *slot = &player->voices[i];
        if (!slot->active || slot->effect || slot->channel != channel || player->handoffs[i].frame)
            continue;
        if (control == 10)
            player->voice_pan[i] = voice_pan(slot, value);
        else if (!slot->releasing) {
            slot->volume = value;
            retarget_envelope_gain(player, i);
        }
    }
}

static int select_program(T64VMusicPlayer *player, unsigned channel, unsigned program)
{
    if (program >= player->bank->program_count)
        return 0;
    T64VMusicProgram instrument;
    int rc = t64v_music_bank_program(player->bank, program, &instrument);
    if (rc < 0)
        return rc;
    player->programs[channel] = (uint8_t)program;
    if (rc) {
        player->volume[channel] = (uint8_t)midi_level(instrument.volume);
        player->pan[channel] = (uint8_t)midi_level(instrument.pan);
        player->priority[channel] = (uint8_t)midi_level(instrument.priority);
        player->vibrato[channel] = instrument.vibrato;
    }
    return 0;
}

static size_t free_voice(const T64VMusicPlayer *player)
{
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        if (!player->voices[i].active && !player->handoffs[i].frame)
            return i;
    }
    return T64V_PCM_MIX_MAX_PANNED_VOICES;
}

static size_t replacement_voice(const T64VMusicPlayer *player, unsigned priority)
{
    size_t target = T64V_PCM_MIX_MAX_PANNED_VOICES;
    const T64VMusicPlayerVoice *best = NULL;
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        const T64VMusicPlayerVoice *slot = &player->voices[i];
        if (player->handoffs[i].frame || slot->priority > priority)
            continue;
        if (!best || slot->priority < best->priority ||
            (slot->priority == best->priority && slot->order < best->order)) {
            target = i;
            best = slot;
        }
    }
    return target;
}

static unsigned synth_frames(unsigned samples, unsigned rate)
{
    return (samples * rate + SYNTH_RATE / 2) / SYNTH_RATE;
}

int t64v_music_player_switch_sequence(T64VMusicPlayer *player, uint8_t *sequence, size_t length,
                                      unsigned tempo_us)
{
    if (!player || !player->rom || !player->bank || !sequence || player->block_frames)
        return T64V_ROM_ERR_PARAM;
    T64VRom *rom = player->rom;
    const T64VMusicBank *bank = player->bank;
    const T64VBoardBuffer buffers[] = {
        {player, sizeof *player}, {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {bank, sizeof *bank}, {bank->control, bank->length},
        {player->schedule.working, player->schedule.length}, {sequence, length},
    };
    if (!t64v_board_buffers_disjoint(buffers, sizeof buffers / sizeof buffers[0]))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    T64VMusicSchedule schedule;
    int rc = t64v_music_schedule_init(&schedule, sequence, length, player->tempo.rate, tempo_us);
    if (rc)
        return rc;
    T64VMusicProgram instrument;
    int program = initial_program(bank, &instrument);
    if (program < 0)
        return program;

    const unsigned fade = synth_frames(SYNTH_REPLACEMENT_FADE, player->tempo.rate);
    unsigned remaining[T64V_PCM_MIX_MAX_PANNED_VOICES] = {0};
    unsigned delay = 0;
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        const T64VMusicPlayerVoice *slot = &player->voices[i];
        if (!slot->active || slot->effect || player->handoffs[i].frame)
            continue;
        const unsigned ramp = player->mix[i].ramp_remaining;
        remaining[i] = slot->releasing && ramp < fade ? ramp : fade;
        if (remaining[i] > delay)
            delay = remaining[i];
    }
    if (delay > UINT64_MAX - player->frame)
        return T64V_ROM_ERR_BOUND;

    /* A replacement waits for the retiring music to free its slots.
     * Keep a release that is already shorter than the switch fade. */
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        if (!remaining[i])
            continue;
        T64VMusicPlayerVoice *slot = &player->voices[i];
        T64VPcmMixVoice *mix = &player->mix[i];
        if (!slot->releasing || mix->ramp_remaining != remaining[i])
            t64v_pcm_mix_set_gains(mix, 0, 0, remaining[i]);
        slot->channel = DETACHED_CHANNEL;
        slot->vibrato.next_frame = 0;
        slot->attacking = 0;
        slot->releasing = 1;
    }

    schedule.frame = player->frame + delay;
    bind_sequence(player, &schedule, (unsigned)program, &instrument);
    return 0;
}

int t64v_music_player_check_track(T64VRom *rom, const T64VMusicBank *bank,
                                  unsigned index, unsigned rate, unsigned tempo_us)
{
    if (!rom || !bank || !bank->control || bank->index != T64V_MUSIC_BANK_SEQUENCE)
        return T64V_ROM_ERR_PARAM;

    uint8_t working[T64V_MUSIC_BUFFER_M782];
    size_t length;
    int rc = t64v_rom_music_sequence_read_m782(rom, index, working, sizeof working, &length);
    if (rc)
        return rc;

    T64VMusicProgram instrument;
    int program = initial_program(bank, &instrument);
    if (program < 0)
        return program;
    T64VMusicSchedule schedule;
    return t64v_music_schedule_init(&schedule, working, length, rate, tempo_us);
}

int t64v_music_selection_play(T64VMusicSelection *selection, T64VRom *rom,
                               const T64VMusicBank *bank, unsigned index, unsigned rate,
                               unsigned tempo_us)
{
    if (!selection || !rom || !bank || !bank->control || bank->index != T64V_MUSIC_BANK_SEQUENCE)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer buffers[] = {
        {selection, sizeof *selection}, {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {bank, sizeof *bank}, {bank->control, bank->length},
    };
    if (!t64v_board_buffers_disjoint(buffers, sizeof buffers / sizeof buffers[0]))
        return T64V_ROM_ERR_PARAM;

    T64VMusicPlayer *player = &selection->player;
    const int playing = player->rom != NULL;
    if (playing && (player->rom != rom || player->bank != bank || player->tempo.rate != rate ||
                    player->block_frames))
        return T64V_ROM_ERR_PARAM;

    /* Playback owns one writable copy, including its loop counters.
     * Stage every new selection in the other buffer. */
    const unsigned slot = player->schedule.working == selection->working[0] ? 1U : 0U;
    uint8_t *working = selection->working[slot];
    size_t length;
    int rc = t64v_rom_music_sequence_read_m782(rom, index, working, T64V_MUSIC_BUFFER_M782, &length);
    if (rc)
        return rc;
    if (playing)
        return t64v_music_player_switch_sequence(player, working, length, tempo_us);
    return t64v_music_player_init(player, rom, bank, working, length, rate, tempo_us);
}

static int prepare_voice(T64VMusicPlayerVoice *slot, const T64VMusicBank *bank,
                         unsigned rate, unsigned note, int bend, T64VMusicEnvelope *envelope)
{
    int rc = t64v_music_voice_init(&slot->voice, &slot->sample, note, rate);
    if (rc)
        return rc;
    if (bend) {
        uint32_t step = t64v_music_voice_bent_step(&slot->voice, bend);
        if (!step)
            return T64V_ROM_ERR_BOUND;
        slot->voice.step = step;
    }
    return t64v_music_bank_envelope(bank, slot->sample.sound.envelope_offset, envelope);
}

static void start_voice(T64VMusicPlayer *player, size_t index, const T64VMusicEnvelope *envelope,
                        unsigned velocity, uint8_t volume, uint8_t pan)
{
    T64VMusicPlayerVoice *slot = &player->voices[index];
    slot->volume = volume;
    player->voice_pan[index] = voice_pan(slot, pan);
    start_envelope(player, index, envelope, velocity);
    slot->releasing = 0;
    slot->sustained = 0;
    slot->active = 1;
    if (!player->handoffs[index].frame)
        slot->order = ++player->next_order;
}

static void start_handoff(T64VMusicPlayer *player, size_t index)
{
    T64VMusicPlayerHandoff *handoff = &player->handoffs[index];
    T64VMusicPlayerVoice *slot = &player->voices[index];

    /* The incoming sample is prepared but unread. Rebind its internal
     * references when it takes ownership of the physical voice. */
    uint64_t order = slot->order;
    *slot = handoff->incoming;
    slot->order = order;
    slot->voice.sample = &slot->sample;
    slot->sample.stream.book = &slot->sample.book;
    slot->sample.stream.context = &slot->sample;
    start_voice(player, index, &handoff->envelope, 127, slot->volume, handoff->pan);
    handoff->frame = 0;
}

static int prepare_effect(T64VMusicPlayerVoice *slot, T64VRom *rom, const T64VMusicBank *bank,
                          unsigned effect, unsigned rate, T64VMusicEnvelope *envelope)
{
    int rc = t64v_music_effect_sample_open(&slot->sample, rom, bank, effect);
    if (rc <= 0)
        return rc;
    rc = prepare_voice(slot, bank, rate, slot->sample.sound.key_base, 0, envelope);
    return rc ? rc : 1;
}

int t64v_music_player_check_effect(T64VRom *rom, const T64VMusicBank *bank,
                                    unsigned effect, unsigned rate)
{
    T64VMusicPlayerVoice voice;
    T64VMusicEnvelope envelope;
    return prepare_effect(&voice, rom, bank, effect, rate, &envelope);
}

static int play_effect(T64VMusicPlayer *player, const T64VMusicBank *bank,
                       unsigned effect, unsigned level, unsigned pan, unsigned priority,
                       int allow_replacement)
{
    if (!player || !player->rom || !bank || !bank->control ||
        bank->index != T64V_MUSIC_BANK_EFFECTS || level > 127 || pan > 127 || player->block_frames)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer buffers[] = {
        {player, sizeof *player}, {bank, sizeof *bank}, {bank->control, bank->length},
    };
    if (!t64v_board_buffers_disjoint(buffers, 3))
        return T64V_ROM_ERR_PARAM;
    T64VRom *rom = player->rom;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    size_t index = free_voice(player);
    int replacing = index == T64V_PCM_MIX_MAX_PANNED_VOICES;
    unsigned delay = 0;
    if (replacing) {
        if (!allow_replacement)
            return 0;
        index = replacement_voice(player, priority);
        if (index == T64V_PCM_MIX_MAX_PANNED_VOICES)
            return 0;
        delay = synth_frames(SYNTH_REPLACEMENT_DELAY, player->tempo.rate);
        if (delay > UINT64_MAX - player->frame)
            return T64V_ROM_ERR_BOUND;
    }

    T64VMusicPlayerHandoff *handoff = &player->handoffs[index];
    T64VMusicPlayerVoice *slot = replacing ? &handoff->incoming : &player->voices[index];
    T64VMusicEnvelope envelope;
    int rc = prepare_effect(slot, rom, bank, effect, player->tempo.rate, &envelope);
    if (rc != 1)
        return rc;
    slot->effect = 1;
    slot->priority = (uint8_t)priority;
    if (replacing) {
        slot->volume = (uint8_t)level;
        handoff->envelope = envelope;
        handoff->pan = (uint8_t)pan;
        handoff->frame = player->frame + delay;
        T64VMusicPlayerVoice *outgoing = &player->voices[index];
        outgoing->attacking = 0;
        outgoing->releasing = 1;
        unsigned fade = synth_frames(SYNTH_REPLACEMENT_FADE, player->tempo.rate);
        t64v_pcm_mix_set_gains(&player->mix[index], 0, 0, fade);
    } else {
        start_voice(player, index, &envelope, 127, (uint8_t)level, (uint8_t)pan);
    }
    return 1;
}

int t64v_music_player_play_effect(T64VMusicPlayer *player, const T64VMusicBank *bank,
                                  unsigned effect, unsigned level, unsigned pan)
{
    return play_effect(player, bank, effect, level, pan, 0, 0);
}

int t64v_music_player_play_effect_priority(T64VMusicPlayer *player, const T64VMusicBank *bank,
                                           unsigned effect, unsigned level, unsigned pan,
                                           unsigned priority)
{
    if (priority > 127)
        return T64V_ROM_ERR_PARAM;
    return play_effect(player, bank, effect, level, pan, priority, 1);
}

static int play_event(T64VMusicPlayer *player, const T64VMusicEventM788 *event)
{
    if (event->kind != T64V_MUSIC_EVENT_CHANNEL_M788)
        return 0;
    unsigned channel = event->status & 15U;
    unsigned type = event->status >> 4;
    if (type == 0xc)
        return select_program(player, channel, event->data1);
    if (type == 0xe)
        return bend_channel(player, channel, event->data1 | (unsigned)event->data2 << 7);
    if (type == 0xb && event->data1 == 16) {
        player->priority[channel] = event->data2;
        return 0;
    }
    if (type == 0xb && event->data1 == 64) {
        set_sustain(player, channel, event->data2);
        return 0;
    }
    if (type == 0xb && (event->data1 == 7 || event->data1 == 10)) {
        control_mix(player, channel, event->data1, event->data2);
        return 0;
    }
    if (type == 8 || (type == 9 && !event->data2)) {
        for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
            const T64VMusicPlayerVoice *slot = &player->voices[i];
            if (!slot->effect && slot->channel == channel && slot->note == event->data1)
                note_off(player, i);
        }
        return 0;
    }
    unsigned program = player->programs[channel];
    if (type != 9 || !event->duration_ticks || program >= player->bank->program_count)
        return 0;
    if (event->duration_ticks > UINT64_MAX - event->tick)
        return T64V_ROM_ERR_BOUND;

    size_t index = free_voice(player);
    if (index == T64V_PCM_MIX_MAX_PANNED_VOICES)
        return 0;
    T64VMusicPlayerVoice *slot = &player->voices[index];
    int rc = t64v_music_sample_open(&slot->sample, player->rom, player->bank, program,
                                    event->data1, event->data2);
    if (rc <= 0)
        return rc;
    T64VMusicEnvelope envelope;
    rc = prepare_voice(slot, player->bank, player->tempo.rate, event->data1,
                       player->bends[channel], &envelope);
    if (rc)
        return rc;

    rc = start_vibrato(player, slot, channel);
    if (rc)
        return rc;
    slot->effect = 0;
    slot->channel = (uint8_t)channel;
    slot->priority = player->priority[channel];
    slot->end_tick = event->tick + event->duration_ticks;
    slot->note = event->data1;
    start_voice(player, index, &envelope, event->data2, player->volume[channel], player->pan[channel]);
    return 0;
}

/* Only calculate a duration deadline up to the next scheduled event.
 * A later tempo change can move deadlines beyond that event. */
static int release_due(T64VMusicPlayer *player, uint64_t *boundary)
{
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        const T64VMusicPlayerVoice *slot = &player->voices[i];
        if (!slot->active || slot->effect || slot->releasing)
            continue;
        if (player->sequence_done) {
            release_voice(player, i);
            continue;
        }
        if (slot->sustained)
            continue;
        if (slot->end_tick <= player->tick) {
            note_off(player, i);
            continue;
        }
        if (slot->end_tick > player->next.event.tick)
            continue;
        uint64_t ticks = slot->end_tick - player->tick;
        T64VPcmTempo tempo = player->tempo;
        uint64_t delta;
        if (ticks > UINT32_MAX || t64v_pcm_tempo_advance(&tempo, (uint32_t)ticks, &delta) ||
            delta > UINT64_MAX - player->tick_frame)
            return T64V_ROM_ERR_BOUND;
        uint64_t at = player->tick_frame + delta;
        if (at <= player->frame)
            note_off(player, i);
        else if (at < *boundary)
            *boundary = at;
    }
    return 0;
}

static int begin_block(T64VMusicPlayer *player, size_t requested)
{
    uint64_t voice_boundary = UINT64_MAX;
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        uint64_t at = player->handoffs[i].frame;
        if (at && at == player->frame)
            start_handoff(player, i);
        else if (at && at < voice_boundary)
            voice_boundary = at;
        finish_attack(player, i);
        T64VMusicPlayerVoice *slot = &player->voices[i];
        if (slot->active && !slot->effect && !at) {
            int rc = update_vibrato(player, slot, &voice_boundary);
            if (rc)
                return rc;
        }
    }
    uint64_t boundary;
    for (unsigned events = 0;; ++events) {
        if (!player->has_event && !player->sequence_done) {
            int rc = t64v_music_schedule_next(&player->schedule, &player->next);
            if (rc < 0)
                return rc;
            player->has_event = rc == 1;
            player->sequence_done = !player->has_event;
        }
        boundary = player->has_event ? player->next.frame : UINT64_MAX;
        int rc = release_due(player, &boundary);
        if (rc)
            return rc;
        if (!player->has_event || player->next.frame > player->frame)
            break;
        /* A malformed zero-time infinite loop may never reach audio. */
        if (events == 65536)
            return T64V_ROM_ERR_BOUND;
        rc = play_event(player, &player->next.event);
        if (rc)
            return rc;
        player->tick = player->next.event.tick;
        player->tick_frame = player->next.frame;
        player->tempo = player->schedule.tempo;
        player->has_event = 0;
    }

    size_t count = requested < T64V_MUSIC_PLAYER_BLOCK ? requested : T64V_MUSIC_PLAYER_BLOCK;
    if (voice_boundary < boundary)
        boundary = voice_boundary;
    if (boundary - player->frame < count)
        count = (size_t)(boundary - player->frame);
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        if (player->voices[i].active && (player->voices[i].attacking || player->voices[i].releasing) &&
            player->mix[i].ramp_remaining < count)
            count = player->mix[i].ramp_remaining;
    }
    if (!count)
        return T64V_ROM_ERR_BOUND;
    memset(player->filled, 0, sizeof player->filled);
    memset(player->block_read_failures, 0, sizeof player->block_read_failures);
    player->block_frames = count;
    player->delivered = 0;
    return 0;
}

static int voice_finished(const T64VMusicPlayerVoice *slot)
{
    const T64VVadpcmStream *stream = &slot->sample.stream;
    int source_end = stream->position == stream->sample_count &&
                     (!stream->repeats || stream->position != stream->loop_end);
    return (slot->voice.ended || source_end) &&
           slot->voice.advance >= slot->voice.end - slot->voice.first;
}

static int mix_block(T64VMusicPlayer *player)
{
    const int16_t *sources[T64V_PCM_MIX_MAX_PANNED_VOICES] = {0};
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        T64VMusicPlayerVoice *slot = &player->voices[i];
        if (!slot->active)
            continue;
        /* Keep voice and envelope timing when only the soundtrack is muted. */
        sources[i] = player->mute_music && !slot->effect ? NULL : player->mono[i];
        size_t filled = player->filled[i];
        if (filled < player->block_frames) {
            size_t written = 0;
            int rc = t64v_music_voice_render(&slot->voice, player->mono[i] + filled,
                                              player->block_frames - filled, &written);
            player->filled[i] += written;
            if (rc) {
                if (rc != T64V_ROM_ERR_IO || !player->recover_sample_reads)
                    return rc;
                const unsigned retries = slot->effect ? 1 : 2;
                if (++player->block_read_failures[i] <= retries)
                    return rc;

                /* The other voices keep their already-rendered prefixes.
                 * Omit the unreadable voice from this unfinished block. */
                slot->active = 0;
                memset(&player->mix[i], 0, sizeof player->mix[i]);
                sources[i] = NULL;
            }
        }
    }
    int rc = t64v_pcm_mix_panned(player->mix, sources, player->voice_pan,
                                T64V_PCM_MIX_MAX_PANNED_VOICES, player->stereo, player->block_frames);
    if (rc)
        return rc;
    for (size_t i = 0; i < T64V_PCM_MIX_MAX_PANNED_VOICES; ++i) {
        T64VMusicPlayerVoice *slot = &player->voices[i];
        if (slot->active && ((slot->releasing && !player->mix[i].ramp_remaining) ||
                             voice_finished(slot))) {
            slot->active = 0;
            memset(&player->mix[i], 0, sizeof player->mix[i]);
        }
    }
    player->frame += player->block_frames;
    return 0;
}

int t64v_music_player_render(T64VMusicPlayer *player, int16_t *output,
                             size_t frames, size_t *written)
{
    if (!player || !player->rom || !player->bank || frames > SIZE_MAX / (2 * sizeof *output))
        return T64V_ROM_ERR_PARAM;
    T64VRom *rom = player->rom;
    const T64VBoardBuffer buffers[] = {
        {player, sizeof *player}, {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {player->bank, sizeof *player->bank}, {player->bank->control, player->bank->length},
        {player->schedule.working, player->schedule.length},
        {output, frames * 2 * sizeof *output}, {written, sizeof *written},
    };
    if (!t64v_board_buffers_disjoint(buffers, 8))
        return T64V_ROM_ERR_PARAM;
    *written = 0;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    while (*written < frames) {
        if (!player->block_frames) {
            int rc = begin_block(player, frames - *written);
            if (rc)
                return rc;
        }
        /* A nonzero delivered count means the block was already mixed. */
        if (!player->delivered) {
            int rc = mix_block(player);
            if (rc)
                return rc;
        }
        size_t count = player->block_frames - player->delivered;
        if (frames - *written < count)
            count = frames - *written;
        memcpy(output + *written * 2, player->stereo + player->delivered * 2,
               count * 2 * sizeof *output);
        player->delivered += count;
        *written += count;
        if (player->delivered == player->block_frames)
            player->block_frames = 0;
    }
    return 0;
}
