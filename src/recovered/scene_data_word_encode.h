#ifndef T64V_SCENE_DATA_WORD_ENCODE_H
#define T64V_SCENE_DATA_WORD_ENCODE_H
#include <stdint.h>
/* M347: authentic original N64 ENCODER 0x8000CEC0..0x8000CFCC,
 * called from original scene initialization 0x8001CD54 and producer
 * 0x800204AC. Derived algebraically in M346 before the original source
 * routine was identified; M347 executes genuine original N64 MIPS and
 * proves exact native C parity, including nested original seed JAL.
 * Inverse of original M77 data-word transform:
 *   decoded[i] = ((~encoded[i]) - i) XOR previous_encoded,
 * with previous_encoded initialized to verified original seed(length).
 * Source scene is host uint32 logical BE words, not a byte-order cast.
 * Encodes bounded non-overlapping buffers only; fail-closed. */
int t64v_scene_data_word_encode(uint32_t *encoded,
    const uint32_t *decoded,uint32_t length_bytes,uint32_t capacity_words);
#endif
