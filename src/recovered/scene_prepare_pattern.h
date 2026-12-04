#ifndef T64V_ORIGINAL_SCENE_PREPARE_PATTERN_H
#define T64V_ORIGINAL_SCENE_PREPARE_PATTERN_H

#include <stdint.h>

/* Original Japanese Nintendo64 Tetris64 source
 * 0x800220C0..0x80022210 (EXTERNAL scene PREPARE).
 * Reads source RAM word 0x800C7A04 and four
 * halfword masks0x800481E4..0x800481EB. Their
 * INITIAL bytes are ROM-backed (see M38 bridge),
 * but original loaded RAM may be modified later.
 * Writes 4 x 64 bytes to original0x800DF5F8.
 *
 * Input masks are caller-owned 8 big-endian bytes,
 * never embedded Nintendo ROM data. Full owner ROM
 * N64 MIPS/native parity must verify this reconstruction.
 */
#define T64V_ORIGINAL_PREPARE_OUT_SIZE 256U
int t64v_original_scene_prepare_pattern(
    uint32_t source_control_word,
    const uint8_t source_four_masks_be[8],
    uint8_t destination_256[256]);

#endif
