#include "alternate_texture_rectangle.h"

void t64v_alternate_texture_rectangle_words(
    uint32_t s1, uint32_t t0, uint32_t t1, uint32_t t2,
    T64VAlternateTextureRectangle *out)
{
    if (out == 0) return;
    out->rectangle_word0 = UINT32_C(0xE4000000) |
        (((s1 + t0) & UINT32_C(0xFFF)) << 12) | t1;
    out->rectangle_word1 = ((s1 & UINT32_C(0xFFF)) << 12) | t2;
    out->half1_word0 = UINT32_C(0xB4000000);
    out->half1_word1 = UINT32_C(0x00000060);
    out->half2_word0 = UINT32_C(0xB3000000);
    out->half2_word1 = UINT32_C(0x04000400);
}
