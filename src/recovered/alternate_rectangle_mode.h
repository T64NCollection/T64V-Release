#ifndef T64V_ALTERNATE_RECTANGLE_MODE_H
#define T64V_ALTERNATE_RECTANGLE_MODE_H
#include <stdint.h>
typedef struct {
    uint32_t s1_scaled;
    uint32_t t7_scaled;
    uint32_t t8_width_plus_64;
} T64VAlternateRectangleMode;
/* Recovered alternate builder PC 0x8001C694..0x8001C6EC.
 * Inputs are original registers at C694: s1, ra, a0, s3, t8 mode byte.
 * Arithmetic deliberately wraps 32-bit like original MIPS. */
void t64v_alternate_rectangle_mode(uint32_t s1, uint32_t ra,
    uint32_t a0, uint32_t s3, uint32_t t8,
    T64VAlternateRectangleMode *out);
#endif
