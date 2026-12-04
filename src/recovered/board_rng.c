#include "board_rng.h"

/* Original at 0x80015804:
   lw v1,20(a0)
   lui/ori 0x6C078965, multu/mflo
   lui/ori 0x012C7535, addu
   sw v1,20(a0)
   jr ra; srl v0,v1,16
 */
uint16_t t64v_board_rng_a(uint32_t *seed) {
    *seed=(*seed * UINT32_C(0x6C078965)) + UINT32_C(0x012C7535);
    return (uint16_t)(*seed >> 16);
}

/* Original at 0x80015830:
   lw v1,24(a0)
   lui/ori 0x7D2B89DD, multu/mflo
   lui/ori 0x01309451, addu
   sw v1,24(a0)
   jr ra; srl v0,v1,16
 */
uint16_t t64v_board_rng_b(uint32_t *seed) {
    *seed=(*seed * UINT32_C(0x7D2B89DD)) + UINT32_C(0x01309451);
    return (uint16_t)(*seed >> 16);
}

void t64v_board_seed_rng_pair(uint16_t global_random,
                              uint32_t *seed_a,
                              uint32_t *seed_b) {
    *seed_a=(uint32_t)global_random;
    *seed_b=~(uint32_t)global_random;
}
