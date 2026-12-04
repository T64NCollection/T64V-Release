#ifndef T64V_BOOT_TABLES_M617_H
#define T64V_BOOT_TABLES_M617_H
#include "t64v_boot_repack_m616.h"
#define T64V_BOOT_TABLE_COUNT_M617 184U
/* Explicit virtual payload addresses: source table words are N64 addresses,
 * never host pointers. This owns the seven table families in source order. */
typedef struct {
    uint32_t guest[184];
    T64VBootRepackM616 texture[184];
} T64VBootTablesM617;
int t64v_rom_boot_tables_m617(T64VRom *,const uint32_t [184],T64VBootTablesM617 *);
int t64v_rom_boot_tables_from_sources_m991(T64VRom *,const uint32_t [184],
    const T64VBootTextureSourceM991 [184],T64VBootTablesM617 *);
/* Last Context A allocation/repack, 1856C..1883C.
 * Linear arena is fully initialized by the source copy before patching.
 * Source texture is released; retained two 9576-byte arenas and three lists. */
typedef struct {
    uint32_t commands_guest,strip_guest,linear_guest,source_guest;
} T64VBootAtlasPlanM617;
typedef struct {
    uint8_t commands[176],strip[9576],linear[9576];
    uint32_t table[3],released_guest;
} T64VBootAtlasM617;
int t64v_rom_boot_atlas_m617(T64VRom *,const T64VBootAtlasPlanM617 *,T64VBootAtlasM617 *);
#endif
