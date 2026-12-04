#include "t64v_drop_tables.h"
#include <string.h>

/* Tetris 64 resident RAM addresses 0x800459C8 and 0x800459D8.
 * Resident mapping is RDRAM = canonical ROM offset + 0x7FFFF400.
 * These are offsets, NOT embedded ROM contents.
 */
#define T64V_DROP16_ROM_OFF UINT32_C(0x000465C8)
#define T64V_DROP31_ROM_OFF UINT32_C(0x000465D8)

int t64v_drop_tables_load(T64VRom *rom, T64VDropTables *tables) {
    T64VDropTables candidate;
    int rc;
    if(!rom || !tables) return T64V_ROM_ERR_PARAM;
    if(!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    memset(&candidate,0,sizeof(candidate));
    rc=t64v_rom_read(rom,T64V_DROP16_ROM_OFF,candidate.interval_mode0,
                     sizeof(candidate.interval_mode0));
    if(rc!=T64V_ROM_OK) return rc;
    rc=t64v_rom_read(rom,T64V_DROP31_ROM_OFF,candidate.interval_other,
                     sizeof(candidate.interval_other));
    if(rc!=T64V_ROM_OK) return rc;
    *tables=candidate;
    return T64V_ROM_OK;
}
