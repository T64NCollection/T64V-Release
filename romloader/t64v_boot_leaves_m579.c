#include "t64v_boot_leaves_m579.h"
#include "t64v_attract_request_internal.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene_input_aggregate.h"
#include "../src/recovered/rng.h"
#include "../src/recovered/marked_rows.h"
#include <string.h>

static int read_word(T64VRom *rom,uint32_t address,uint32_t *out)
{
    uint8_t b[4];
    if(address<0x80000400U || address>0x807ff3fcU || (address&3U))
        return T64V_ROM_ERR_BOUND;
    int rc=t64v_rom_read(rom,address-0x7ffff400U,b,sizeof b);
    if(!rc)*out=t64v_read_be32(b);
    return rc;
}
int t64v_rom_boot_leaf_m579(T64VRom *rom,T64VBootLeafM579 leaf,
    uint8_t scene[360],const uint8_t pads[64],T64VBootGlobalsM579 *globals)
{
    if(!rom || !rom->file || !rom->fully_verified || !scene || !pads || !globals)
        return T64V_ROM_ERR_PARAM;
    T64VBoardBuffer regions[]={{rom,sizeof *rom},{scene,360},{pads,64},
        {globals,sizeof *globals},{rom->cache,rom->cache_size}};
    if(!t64v_board_buffers_disjoint(regions,sizeof regions/sizeof regions[0]))
        return T64V_ROM_ERR_PARAM;
    uint8_t next[360];memcpy(next,scene,sizeof next);
    T64VBootGlobalsM579 g=*globals;
    uint32_t address;
    switch(leaf){
    case T64V_BOOT_PHASE0:case T64V_BOOT_PHASE1:case T64V_BOOT_PHASE2:
        address=0x80041d40U+4U*(unsigned)leaf;
        t64v_write_be16(next+8,leaf==T64V_BOOT_PHASE2?1800:180);
        t64v_write_be16(next+24,(int16_t)(leaf+1));
        if(leaf==T64V_BOOT_PHASE2){t64v_write_be16(next+12,0);t64v_write_be16(next+14,45);}
        break;
    case T64V_BOOT_TITLE_CONFIRM:{
        t64v_write_be16(next+8,1800);t64v_write_be16(next+24,4);
        g.title_word=0;
        t64v_write_be16(next+62,(int16_t)t64v_original_first_matching_controller(pads,0x9000));
        unsigned index=(93U*t64v_rng_next_u16(&g.seed))>>16;
        uint32_t table;
        int rc=read_word(rom,0x80041d1cU+16U*(index/31U),&table);
        if(rc)return rc;
        if(table>UINT32_MAX-4U*(index%31U))return T64V_ROM_ERR_BOUND;
        address=table+4U*(index%31U);
        break;
    }
    case T64V_BOOT_TITLE_TIMEOUT:
        return t64v_rom_request_attract_m714(rom,scene,&globals->resource);
    default:return T64V_ROM_ERR_PARAM;
    }
    int rc=read_word(rom,address,&g.resource);
    if(rc)return rc;
    memcpy(scene,next,sizeof next);*globals=g;
    return 0;
}
