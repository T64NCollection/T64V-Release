#include "alternate_rectangle_mode.h"
void t64v_alternate_rectangle_mode(uint32_t s1, uint32_t ra,
    uint32_t a0, uint32_t s3, uint32_t t8,
    T64VAlternateRectangleMode *out)
{
    if (out == 0) return;
    switch (t8 & 3U) {
    case 0:
        s1 = (s1 - ra) + a0;
        break;
    case 1:
        break;
    case 2:
    case 3:
        s1 -= ((ra - a0) >> 1) | ((ra - a0) & UINT32_C(0x80000000));
        break;
    }
    out->s1_scaled = s1 << 2;
    out->t7_scaled = a0 << 2;
    out->t8_width_plus_64 = (s3 << 2) + 64U;
}
