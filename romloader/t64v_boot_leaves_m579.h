#ifndef T64V_BOOT_LEAVES_M579_H
#define T64V_BOOT_LEAVES_M579_H
#include "t64v_rom_reader.h"
/* Caller-owned original globals, not a complete boot scheduler. */
typedef struct {
    uint32_t seed;          /* 800415D4 */
    uint32_t resource;      /* 800DD554 */
    uint32_t title_word;    /* 800469CC */
} T64VBootGlobalsM579;
typedef enum {
    T64V_BOOT_PHASE0, T64V_BOOT_PHASE1, T64V_BOOT_PHASE2,
    T64V_BOOT_TITLE_CONFIRM, T64V_BOOT_TITLE_TIMEOUT
} T64VBootLeafM579;
int t64v_rom_boot_leaf_m579(T64VRom *rom,T64VBootLeafM579 leaf,
    uint8_t scene[360],const uint8_t pads[64],T64VBootGlobalsM579 *globals);
#endif
