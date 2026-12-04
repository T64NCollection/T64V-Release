#ifndef T64V_SCENE4_ORIGINAL_RESOURCE_STRING_H
#define T64V_SCENE4_ORIGINAL_RESOURCE_STRING_H
#include <stddef.h>
#include <stdint.h>
/* Source helper 0x80027D3C: count bytes before first zero byte.
 * This bounded API rejects unterminated input, unlike unbounded guest RAM. */
int t64v_original_scene4_resource_strlen(const uint8_t *data,
    size_t length,size_t *out_count);
#endif
