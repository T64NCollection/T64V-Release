#ifndef T64V_SCENE4_ORIGINAL_RESOURCE_EVAL_H
#define T64V_SCENE4_ORIGINAL_RESOURCE_EVAL_H
#include <stddef.h>
#include <stdint.h>
#include "scene4_original_resource_nonempty_tail.h"
/* Composition of source 0x8001C89C..0x8001CA38 resource leaf:
 * empty string -> M318, nonempty+packed multiplier -> M332,
 * nonempty+zero multiplier -> M333 ROM-provided width tables.
 * Caller supplies a bounded, terminated original string and the
 * authenticated user ROM's map/width bytes for the table branch.
 * This is a LEAF value calculation; NOT whole N64 scene4 runtime. */
int t64v_original_scene4_resource_eval(
    const uint8_t *string,size_t capacity,
    const uint8_t *selectors,size_t selectors_count,
    const uint8_t *widths,size_t widths_count,
    uint32_t second_argument,uint32_t third_argument,
    uint32_t packed_fourth_argument,
    T64VOriginalResourceNonemptyTail *result);
#endif
