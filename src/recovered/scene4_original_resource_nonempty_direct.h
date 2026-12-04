#ifndef T64V_SCENE4_ORIGINAL_RESOURCE_NONEMPTY_DIRECT_H
#define T64V_SCENE4_ORIGINAL_RESOURCE_NONEMPTY_DIRECT_H
#include <stddef.h>
#include <stdint.h>
#include "scene4_original_resource_nonempty_tail.h"
/* Original scene4 leaf 0x8001C89C, but ONLY when original strlen is >0
 * and packed argument 4 bits 23:16 are NONZERO. This branch does not
 * access the global character-mapping tables at 0x80046910/0x80046990.
 * Output leaves unchanged on unsupported inputs; never an entire scene
 * transition, ROM resource loader or source-string parser. */
int t64v_original_scene4_resource_nonempty_direct(
    const uint8_t *string,size_t capacity,
    uint32_t second_argument,uint32_t third_argument,
    uint32_t packed_fourth_argument,
    T64VOriginalResourceNonemptyTail *result);
#endif
