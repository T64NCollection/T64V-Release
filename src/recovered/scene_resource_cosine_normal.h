#ifndef T64V_ORIGINAL_RESOURCE_COSINE_NORMAL_H
#define T64V_ORIGINAL_RESOURCE_COSINE_NORMAL_H
#include <stdint.h>
/* M360 owner ROM verified ORIGINAL Nintendo 64 source cosine-style
 * helper 0x80027E60..0x80027F9C NORMAL finite path. Inputs are
 * IEEE754 single-precision F12 bits, outputs original F0 bits.
 * Source constants reproduced as IEEE754 scalar words, not media.
 * Strictly bounded to original exponent9<310, finite input and
 * |x| <= 64, where N64 CVT/trunc integer and range are defined.
 * M359 exceptional path separate. FPU flags/traps not emulated.
 */
int t64v_original_resource_cosine_normal(uint32_t f12_bits,
    uint32_t *f0_bits);
#endif
