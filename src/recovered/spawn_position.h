#ifndef T64V_SPAWN_POSITION_H
#define T64V_SPAWN_POSITION_H
#include <stdint.h>

/*
 * Original Japanese Tetris 64: N64 VRAM 0x800161DC..0x800162E8.
 * Reconstruct shape-size-aware initial x/y placement. Original
 * shape pointer is selected externally via owner's ROM 0x8001578C.
 *
 * 'which' follows original a1:
 *    odd  -> preview position fields +0x36A/+0x36C
 *    zero -> active x/y fields +0x358/+0x35A
 *    even nonzero -> only active y field +0x35A
 * Offsets and exact semantics validated by original MIPS comparisons.
 */
typedef struct {
    int16_t board_width;     /* original board+0x374 */
    uint8_t special_height;  /* original board+0x2C5, selects 9 vs 10 */
    int16_t active_size;     /* original board+0x34A */
    int16_t preview_size;    /* original board+0x368 */
    int16_t active_x;       /* original board+0x358 */
    int16_t active_y;       /* original board+0x35A */
    int16_t preview_x;      /* original board+0x36A */
    int16_t preview_y;      /* original board+0x36C */
} T64VSpawnPosition;

/* 'shape' must be nonempty 25-byte ROM data, already validated by
 * t64v_rom_shape5_load. This primitive does not modify random state.
 */
void t64v_spawn_position(T64VSpawnPosition *s,
                         const uint8_t shape[25],int32_t which);
#endif
