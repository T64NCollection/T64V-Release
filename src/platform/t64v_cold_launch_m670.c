#include "t64v_cold_launch_m670.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
int t64v_cold_launch_init_m670(T64VRom *rom,const uint32_t samples[5],const char *dir,T64VColdGraphicsM623 *out)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{samples,20},
        {dir,dir?strlen(dir)+1:0},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,5))return -1;
    T64VColdGraphicsInputM623 input={0};
    uint8_t b[4];
    if(t64v_rom_read(rom,0x800415d4U-0x7ffff400U,b,4))return -1;
    input.worker.globals.seed=t64v_read_be32(b);
    if(t64v_rom_read(rom,0x800469ccU-0x7ffff400U,b,4))return -1;
    input.worker.globals.title_word=t64v_read_be32(b);
    input.first_random=samples[0];
    memcpy(input.node_random,samples+1,16);
    input.audio_count=4;
    size_t n=T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES;
    uint8_t *initial=calloc(1,2*n+27648U);if(!initial)return T64V_ROM_ERR_MEMORY;
    input.workspace_initial[0]=initial;
    input.workspace_initial[1]=initial+n;
    input.indexed_initial=initial+2*n;
    int rc=t64v_cold_graphics_init_m623(rom,&input,dir,out);
    free(initial);return rc;
}
