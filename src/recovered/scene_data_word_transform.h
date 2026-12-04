#ifndef T64V_ORIGINAL_SCENE_DATA_WORD_TRANSFORM_H
#define T64V_ORIGINAL_SCENE_DATA_WORD_TRANSFORM_H
#include <stdint.h>
/* Original 0x8000CDF0..0x8000CEBC seed helper and
 * 0x8000CFD0..0x8000D0F4 source word transformation.
 * This is ORIGINAL virtual N64 RAM data, not physical hardware.
 * Only bounded, non-overlapping, caller-owned BE32 word arrays. */
uint32_t t64v_original_scene_data_seed(uint32_t length_bytes);
/* 0 on success, -1 invalid pointers, capacity, alignment, or length.
 * A zero-length input is valid. No mutation on rejection. */
int t64v_original_scene_data_word_transform(uint32_t *destination,
    const uint32_t *source,uint32_t length_bytes,uint32_t capacity_words);
#endif
