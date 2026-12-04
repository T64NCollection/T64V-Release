#ifndef T64V_SPAWN_BRIDGE_H
#define T64V_SPAWN_BRIDGE_H
#include "t64v_rom_reader.h"
#include "../src/recovered/spawn_position.h"
#include <stdint.h>

/* ROM-first original 0x800161DC spawn placement:
 * shape group, variant and selector come from caller board state,
 * original shape data comes ONLY from SHA-256 verified owner's ROM.
 */
typedef struct {
    T64VSpawnPosition positions;
    int16_t active_group;       /* original board+0x348 */
    int16_t active_variant;     /* original board+0x34C */
    int16_t active_selector;    /* original board+0x350 */
    int16_t preview_group;      /* original board+0x366 */
    int16_t preview_variant;    /* original board+0x36E */
    int16_t preview_selector;   /* original board+0x372 */
    uint8_t alternate_tables;  /* original board+0x2C4 */
} T64VSpawnFromRom;

/* which&1: preview placement, else active. which==0 rewrites active
 * x and y; even nonzero rewrites only active y. Mirrors original MIPS.
 * Returns error with no state mutation on failed ROM lookup.
 */
int t64v_spawn_from_rom(T64VRom *rom, T64VSpawnFromRom *state,
                        int32_t which);
#endif
