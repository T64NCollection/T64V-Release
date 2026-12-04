#ifndef T64V_LOCK_BRIDGE_H
#define T64V_LOCK_BRIDGE_H
#include "t64v_rom_reader.h"
#include "../src/recovered/piece_lock.h"
#include <stdint.h>

/* ROM-first collision-checked adapter to the original N64 lock
 * writer 0x80015FE8. The native original writer itself does not
 * validate bounds/collision; this adapter checks before writing.
 * Original 5x5 piece data is loaded only from verified owner ROM.
 */
typedef struct {
    T64VLockPiece active;
    int16_t active_group;      /* board+0x348 */
    int16_t active_variant;    /* board+0x34C */
    int16_t display_selector;  /* board+0x352, ORIGINAL lock resolver arg */
    uint8_t alternate_tables; /* board+0x2C4 */
    int16_t board_width;       /* board+0x374 */
    int16_t board_height;      /* board+0x376 */
    uint8_t *occupied;        /* board+0x378, 20-byte row stride */
} T64VOriginalLockState;

/* Returns T64V_ROM_OK on valid write, ROM_ERR_BOUND on illegal board
 * placement, other ROM errors on unverified/missing/invalid shape
 * data. Guarantees no playfield writes on error.
 * The occupancy allocation must cover the validated board height
 * at stride 20; actual original game board dimensions <= 20x32.
 */
int t64v_rom_lock_shape(T64VRom *rom,T64VOriginalLockState *board);
#endif
