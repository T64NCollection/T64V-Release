/* Exact behavior of Tetris 64 ROM 0x8000EF70..0x8000EFA8.
 * Source evidence: private/analysis/startup.asm. No game data embedded.
 * Original code stores 32-bit seed at RDRAM 0x800415D4; expose it as a
 * caller-owned pointer to keep recovered logic platform-independent.
 */
#include "rng.h"
uint16_t t64v_rng_next_u16(uint32_t *state) {
    *state=(*state * UINT32_C(0x7D2B89DD)) + UINT32_C(0x012C7535);
    return (uint16_t)(*state >> 16);
}
