#include "t64v_spawn_bridge.h"
#include "t64v_shape5_rom.h"

int t64v_spawn_from_rom(T64VRom *rom, T64VSpawnFromRom *state,
                        int32_t which) {
    uint8_t shape[25];
    int rc;
    if(!rom || !state) return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file) return T64V_ROM_ERR_REVISION;
    if(which&1) {
        rc=t64v_rom_shape5_load(rom,state->preview_group,
             state->preview_variant,state->preview_selector,
             state->alternate_tables,shape);
    } else {
        rc=t64v_rom_shape5_load(rom,state->active_group,
             state->active_variant,state->active_selector,
             state->alternate_tables,shape);
    }
    if(rc!=T64V_ROM_OK) return rc;
    t64v_spawn_position(&state->positions,shape,which);
    return T64V_ROM_OK;
}
