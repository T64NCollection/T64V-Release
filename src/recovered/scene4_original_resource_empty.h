#ifndef T64V_SCENE4_ORIGINAL_RESOURCE_EMPTY_H
#define T64V_SCENE4_ORIGINAL_RESOURCE_EMPTY_H
#include <stdint.h>
/* Source 0x8001C8C4..0x8001C8E4, ONLY if strlen 0x80027D3C returned 0.
 * The original helper packs the low 16 bits of its second argument into
 * the upper halfword and adds its third argument with MIPS 32-bit wrap. */
typedef struct { uint32_t word0,word1; } T64VOriginalResourceEmpty;
int t64v_original_scene4_resource_empty(uint32_t second_argument,
    uint32_t third_argument,T64VOriginalResourceEmpty *result);
#endif
