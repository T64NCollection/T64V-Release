#include "t64v_boot_owner_m584.h"
#include "t64v_boot_resources_m583.h"
#include "t64v_board_buffers_internal.h"
#include <stdlib.h>
int t64v_rom_boot_owner_m584(T64VRom *rom,const T64VBootPlanM581 *plan,
    uint32_t copy,uint32_t cmd,uint32_t guest,T64VOriginalInitHook hook,void *ctx,
    T64VBootRuntimeM581 *out)
{
    if(!rom||!rom->file||!rom->fully_verified||!plan||plan->resources||!hook||!out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {plan,sizeof(*plan)},{out,sizeof(*out)},
        {plan->workspace_initial[0],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},
        {plan->workspace_initial[1],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES}};
    if(!t64v_board_buffers_disjoint(regions,6))return -1;
    T64VOriginalSceneResourcePairs *resources=malloc(sizeof(*resources));
    if(!resources)return T64V_ROM_ERR_MEMORY;
    int rc=t64v_rom_boot_resources_m583(rom,copy,cmd,guest,resources);
    if(!rc){
        T64VBootPlanM581 p=*plan;p.resources=resources;
        rc=t64v_rom_boot_construct_m581(rom,&p,hook,ctx,out);
    }
    free(resources);return rc;
}
