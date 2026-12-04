#ifndef T64V_ALTERNATE_TEXTURE_RECTANGLE_H
#define T64V_ALTERNATE_TEXTURE_RECTANGLE_H
#include <stdint.h>

typedef struct {
    uint32_t rectangle_word0;
    uint32_t rectangle_word1;
    uint32_t half1_word0;
    uint32_t half1_word1;
    uint32_t half2_word0;
    uint32_t half2_word1;
} T64VAlternateTextureRectangle;

/* Original alternate builder PC 0x8001C7FC..0x8001C848.
 * s1, t0 and t1/t2 are upstream source registers, not screen coordinates
 * established by this helper. Does not resolve textures or draw pixels. */
void t64v_alternate_texture_rectangle_words(
    uint32_t s1, uint32_t t0, uint32_t t1, uint32_t t2,
    T64VAlternateTextureRectangle *out);
#endif
