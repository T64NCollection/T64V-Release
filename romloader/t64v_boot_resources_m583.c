#include "t64v_boot_resources_m583.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/alternate_indexed_atlas_resource.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
int t64v_rom_boot_resources_m583(T64VRom *rom,uint32_t copy,uint32_t command,
    uint32_t guest,T64VOriginalSceneResourcePairs *out)
{
    if(!rom||!rom->file||!rom->fully_verified||!out)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    const uint32_t base[]={copy,command,guest},size[]={5632,2464,128};
    for(unsigned i=0;i<3;i++){
        if(!base[i]||(base[i]&3U)||base[i]>UINT32_MAX-size[i])return -1;
        for(unsigned j=0;j<i;j++)
            if(base[i]<base[j]+size[j]&&base[j]<base[i]+size[i])return -1;
    }
    T64VOriginalSceneResourcePairs *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    n->copied_base=copy;n->command_base=command;
    uint8_t handles[176],stream[128],decoded[88];
    int rc=-1;
    if(t64v_rom_read(rom,0x80041d68U-0x7ffff400U,handles,sizeof(handles)))goto done;
    for(unsigned row=0;row<22;row++)for(unsigned col=0;col<2;col++){
        uint32_t h=t64v_read_be32(handles+4*(row+22*col));
        size_t count=0;
        if(h>T64V_ROM_SIZE-sizeof(stream)||t64v_rom_read(rom,h,stream,sizeof(stream)))goto done;
        if((stream[0]!=3&&stream[0]!=4)||stream[1]||stream[2]||stream[3]!=84||
           t64v_alternate_atlas_lz_stream(stream,sizeof(stream),decoded,sizeof(decoded),&count)||
           count!=88||t64v_read_be16(decoded)!=8||t64v_read_be16(decoded+2)!=8||
           !t64v_read_be16(decoded+4)||t64v_read_be16(decoded+6)!=8||
           t64v_alternate_indexed_atlas_resource(decoded,count,n->source_data[row][col],128,0))goto done;
        n->source_address[row][col]=guest;
    }
    *out=*n;rc=0;
done:free(n);return rc;
}
