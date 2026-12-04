#include "t64v_original_effect_registration_m841.h"
#include "t64v_board_buffers_internal.h"
#include <stdint.h>

enum {
    SOURCE_EFFECT_SAMPLE_BEGIN_M841 = 0x13de70U,
    SOURCE_EFFECT_SAMPLE_END_M841 = 0x16c710U,
};

int t64v_original_effect_registration_m841(
    const T64VMusicBank *bank,
    unsigned original_player_capacity,
    unsigned fresh_empty_player,
    T64VOriginalEffectRegistrationM841 *out)
{
    if (!bank || !out)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {bank, sizeof *bank},
        {bank->control, bank->length},
        {out, sizeof *out},
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof regions / sizeof regions[0]) ||
        original_player_capacity != T64V_ORIGINAL_EFFECT_HANDLES_M841 ||
        fresh_empty_player != 1U ||
        bank->index != T64V_MUSIC_BANK_EFFECTS ||
        bank->program_count != 1U || bank->sample_rate != 44100U)
        return T64V_ROM_ERR_PARAM;

    T64VMusicProgram program;
    int rc = t64v_music_bank_program(bank, 0U, &program);
    if (rc != 1 || program.sound_count != T64V_ORIGINAL_EFFECT_HANDLES_M841)
        return T64V_ROM_ERR_BOUND;

    uint32_t unique_samples[T64V_ORIGINAL_EFFECT_DISTINCT_WAVES_M841][2] = {{0}};
    unsigned unique_count = 0;
    T64VOriginalEffectRegistrationM841 next = {0};
    for (unsigned ordinal = 0; ordinal < T64V_ORIGINAL_EFFECT_HANDLES_M841; ++ordinal) {
        T64VMusicSound sound;
        rc = t64v_music_bank_sound(bank, 0U, ordinal, &sound);
        if (rc != 1 || sound.sample_offset < SOURCE_EFFECT_SAMPLE_BEGIN_M841 ||
            sound.sample_offset >= SOURCE_EFFECT_SAMPLE_END_M841 ||
            sound.sample_bytes == 0U ||
            sound.sample_bytes > SOURCE_EFFECT_SAMPLE_END_M841 - sound.sample_offset)
            return T64V_ROM_ERR_BOUND;
        unsigned j = 0;
        while (j < unique_count &&
               (unique_samples[j][0] != sound.sample_offset ||
                unique_samples[j][1] != sound.sample_bytes))
            ++j;
        if (j == unique_count) {
            if (unique_count >= T64V_ORIGINAL_EFFECT_DISTINCT_WAVES_M841)
                return T64V_ROM_ERR_BOUND;
            unique_samples[j][0] = sound.sample_offset;
            unique_samples[j][1] = sound.sample_bytes;
            ++unique_count;
        }
        next.sound_ordinal[ordinal] = (uint8_t)ordinal;
        next.original_initial_handle[ordinal] = (int16_t)ordinal;
        ++next.registered;
    }
    if (unique_count != T64V_ORIGINAL_EFFECT_DISTINCT_WAVES_M841)
        return T64V_ROM_ERR_BOUND;
    next.distinct_waves = unique_count;
    *out = next;
    return T64V_ROM_OK;
}
