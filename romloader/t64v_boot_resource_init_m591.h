#ifndef T64V_BOOT_RESOURCE_INIT_M591_H
#define T64V_BOOT_RESOURCE_INIT_M591_H
#include "t64v_boot_resource_gate_m590.h"
/* Original transition initialization 12618..126C8. The caller has
 * already acquired/copy-prepared the three original 320x240 buffers.
 * Only original RNG, ROM pattern fetch, and published globals are
 * reconstructed here. No visual transition or queue emulation. */
typedef struct {
    T64VBootResourceGateM590 gate;
    uint32_t mirror; /* 80042EF4 */
    uint32_t previous_index,mode,pattern_kind; /* 800DD504/508/50C */
    uint8_t pattern[64]; /* 800DD510 */
} T64VBootResourceInitM591;
int t64v_boot_resource_init_m591(T64VRom *,uint32_t *seed,
    uint32_t current,uint32_t previous,uint32_t scratch,T64VBootResourceInitM591 *);
#endif
