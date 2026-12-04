#ifndef T64V_BOOT_CONTEXT_B_M619_H
#define T64V_BOOT_CONTEXT_B_M619_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t command_guest,source_guest[5];
} T64VBootContextBPlanM619;
typedef struct {
    uint8_t pattern[2048];
    uint8_t source[5][77312];
    uint8_t commands[14160];
    uint32_t table[5];
} T64VBootContextBM619;
/* Original Context B prefix 20A28..20ADC, including complete 20610
 * display-list builder. Five indexed 320x240 resources retained raw. */
int t64v_rom_boot_context_b_m619(T64VRom *,const T64VBootContextBPlanM619 *,T64VBootContextBM619 *);
#endif
