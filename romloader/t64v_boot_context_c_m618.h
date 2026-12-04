#ifndef T64V_BOOT_CONTEXT_C_M618_H
#define T64V_BOOT_CONTEXT_C_M618_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t pixels[2],commands[2],source[2];
} T64VBootContextCPlanM618;
typedef struct {
    uint8_t large[20480],large_cmd[2240],small[1280],small_cmd[560];
    uint32_t large_table[40],small_table[10],released[2];
} T64VBootContextCM618;
/* Context C 1BE30..1C1D4. Source allocator addresses explicit; all
 * output generated from verified owner ROM. No GPU/OS calls. */
int t64v_rom_boot_context_c_m618(T64VRom *,const T64VBootContextCPlanM618 *,T64VBootContextCM618 *);
#endif
