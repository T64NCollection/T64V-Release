#ifndef T64V_SCENE_BOARD_PALETTES_M653_H
#define T64V_SCENE_BOARD_PALETTES_M653_H
#include <stdint.h>
#include <stddef.h>
#define T64V_BOARD_PALETTE_BASE_M653 0x800dd7e0U
#define T64V_BOARD_PALETTE_BYTES_M653 576U
/* Original 18AC0 startup palette synthesis and 18A14/18A68 helpers.
 * Output is contiguous big-endian source RAM bytes, not synthetic colors. */
int t64v_board_palettes_m653(uint8_t *,size_t);
#endif
