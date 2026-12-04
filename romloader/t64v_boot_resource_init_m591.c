#include "t64v_boot_resource_init_m591.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/rng.h"
#include "../src/recovered/marked_rows.h"
int t64v_boot_resource_init_m591(T64VRom *rom,uint32_t *seed,
    uint32_t current,uint32_t previous,uint32_t scratch,T64VBootResourceInitM591 *out)
{
    if(!rom||!rom->file||!rom->fully_verified||!seed||!out)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {seed,sizeof(*seed)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    const uint32_t ptr[]={current,previous,scratch};
    for(unsigned i=0;i<3;i++){
        if(!ptr[i]||(ptr[i]&3U)||ptr[i]>UINT32_MAX-153600U)return -1;
        for(unsigned j=0;j<i;j++)
            if(ptr[i]<ptr[j]+153600U&&ptr[j]<ptr[i]+153600U)return -1;
    }
    T64VBootResourceInitM591 n={0};
    uint32_t s=*seed;
    unsigned idx=t64v_rng_next_u16(&s)>>11;
    uint8_t b[4];
    int rc=t64v_rom_read(rom,0x80041ec8U-0x7ffff400U+4U*idx,b,4);
    if(rc)return rc;
    uint32_t handle=t64v_read_be32(b);
    rc=t64v_rom_read(rom,handle,n.pattern,sizeof(n.pattern));
    if(rc)return rc;
    n.pattern_kind=t64v_rng_next_u16(&s)>>13;
    n.mode=t64v_rng_next_u16(&s)>>12;
    n.previous_index=UINT32_MAX;
    n.gate.busy=current;n.gate.previous=previous;n.gate.scratch=scratch;
    *seed=s;*out=n;return 0;
}
