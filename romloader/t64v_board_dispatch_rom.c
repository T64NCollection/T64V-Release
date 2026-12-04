#include "t64v_board_dispatch_rom.h"
#include <stddef.h>

#define ORIGINAL_RESIDENT_BIAS UINT32_C(0x7FFFF400)
#define ORIGINAL_BOARD_TABLE_VRAM UINT32_C(0x8004AFD0)
#define ORIGINAL_SOURCE_START UINT32_C(0x80013388)
#define ORIGINAL_SOURCE_END UINT32_C(0x80013A30)

int t64v_rom_board_state_target(
    T64VRom *rom,int32_t signed_state,uint32_t *target_vram) {
    uint8_t raw[4];
    uint32_t addr;
    int rc;
    if(!rom || !target_vram)return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file)
        return T64V_ROM_ERR_REVISION;
    /* Original 0x8001348C SLTIU treats negative states
     * as unsigned-large and skips the 9-way jump table.
     */
    if((uint32_t)signed_state>=T64V_ORIGINAL_BOARD_STATE_COUNT)
        return T64V_ROM_ERR_BOUND;
    rc=t64v_rom_read(rom,
        ORIGINAL_BOARD_TABLE_VRAM-ORIGINAL_RESIDENT_BIAS+
        4U*(uint32_t)signed_state,raw,sizeof(raw));
    if(rc!=T64V_ROM_OK)return rc;
    addr=((uint32_t)raw[0]<<24)|((uint32_t)raw[1]<<16)|
         ((uint32_t)raw[2]<<8)|(uint32_t)raw[3];
    if(addr<ORIGINAL_SOURCE_START || addr>=ORIGINAL_SOURCE_END ||
       (addr&3U)!=0U)return T64V_ROM_ERR_REVISION;
    *target_vram=addr;
    return T64V_ROM_OK;
}
