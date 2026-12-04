#ifndef T64V_RECOVERED_RNG_H
#define T64V_RECOVERED_RNG_H
#include <stdint.h>
/* The original function at 0x8000EF70 advances a shared 32-bit seed. */
uint16_t t64v_rng_next_u16(uint32_t *state);
#endif
