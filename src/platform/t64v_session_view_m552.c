#include "t64v_session_view_m552.h"
#include "../../romloader/t64v_shape5_rom.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
int t64v_session_view_m552(T64VRom *rom,const T64VMultiFrameM505 *frame,
    T64VSessionViewM552 *out)
{
    if(!rom || !frame || !out || !rom->fully_verified || !rom->file)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {frame,sizeof(*frame)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    const uint8_t *s=frame->setup.scene;
    int phase=t64v_read_be16(s+20),mask=t64v_read_be16(s+64),owner=0;
    if(t64v_read_be16(s+4)!=1 || (phase!=5 && phase!=7 && phase!=9) ||
       (mask!=1 && mask!=2 && mask!=4 && mask!=8))return -1;
    while(!(mask&(1<<owner)))owner++;
    const uint8_t *b=frame->slot.boards[owner];
    #define H(off) t64v_read_be16(b+(off))
    if(!b[0x314] || H(0x312)!=owner || H(0x2e6)!=(phase-5)/2 ||
       H(0x2e8)<1 || H(0x2e8)>3 || H(0x374)<1 || H(0x374)>20 ||
       H(0x376)<1 || H(0x376)>32 || H(0x31a)<0 || H(0x31a)>8)return -1;
    T64VSessionViewM552 v={0};
    v.owner=owner;v.category=H(0x2e6);v.mode=H(0x2e8);
    v.width=H(0x374);v.height=H(0x376);v.state=H(0x31a);
    v.level=H(0x32e);v.lines=H(0x338);v.paused=t64v_read_be16(s+70);
    v.score=t64v_read_be32(b+0x2d4);v.record=t64v_read_be32(b+0x2d8);
    v.active=(T64VSessionPieceM552){.group=H(0x348),.variant=H(0x34c),
        .size_flag=H(0x34a),.selector=H(0x350),.display_selector=H(0x352),
        .x=H(0x358),.y=H(0x35a),.extra=H(0x34e)};
    v.preview=(T64VSessionPieceM552){.group=H(0x366),.variant=H(0x36e),
        .size_flag=H(0x368),.selector=H(0x372),.display_selector=H(0x372),
        .x=H(0x36a),.y=H(0x36c),.extra=H(0x370)};
    #undef H
    if(t64v_rom_shape5_load(rom,v.active.group,v.active.variant,v.active.selector,
            b[0x2c4],v.active.shape) ||
       t64v_rom_shape5_load(rom,v.preview.group,v.preview.variant,v.preview.selector,
            b[0x2c4],v.preview.shape))return -1;
    memcpy(v.grid,b+0x378,sizeof(v.grid));
    memcpy(v.motion,b+0x620,sizeof(v.motion));
    memcpy(v.marked,b+0x8c8,sizeof(v.marked));
    for(unsigned i=0;i<32;i++)v.blink[i]=t64v_read_be32(b+0x1b4+4*i);
    *out=v;return 0;
}
