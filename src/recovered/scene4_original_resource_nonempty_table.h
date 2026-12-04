#ifndef T64V_SCENE4_ORIGINAL_RESOURCE_NONEMPTY_TABLE_H
#define T64V_SCENE4_ORIGINAL_RESOURCE_NONEMPTY_TABLE_H
#include <stddef.h>
#include <stdint.h>
#include "scene4_original_resource_nonempty_tail.h"
/* Source 0x8001C970..0x8001CA24 character-table resource branch.
 * Only nonempty strings with packed arg4 bits23:16 ==0. selectors must
 * be the owner's original RAM table 0x80046910 (128 bytes), widths the
 * owner's 0x80046990. The caller supplies table bytes from a validated
 * USER-SUPPLIED ROM; no copyrighted table contents live in source.
 * The function checks every lookup and never modifies result on error. */
int t64v_original_scene4_resource_nonempty_table(
    const uint8_t *string,size_t capacity,
    const uint8_t *selectors,size_t selectors_count,
    const uint8_t *widths,size_t widths_count,
    uint32_t second_argument,uint32_t third_argument,
    uint32_t packed_fourth_argument,
    T64VOriginalResourceNonemptyTail *result);
#endif
