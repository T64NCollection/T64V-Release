#include "t64v_boot_overlay_m621.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static void emit(uint8_t **p,uint32_t x,uint32_t y)
{
    t64v_write_be32(*p,x);t64v_write_be32(*p+4,y);*p+=8;
}
static uint32_t xy(unsigned x,unsigned y)
{
    return ((x*4&0xfffU)<<12)|(y*4&0xfffU);
}
int t64v_rom_boot_overlay_m621(T64VRom *rom,const T64VBootOverlayPlanM621 *p,T64VBootOverlayM621 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{p,sizeof(*p)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||p->command_guest<0x80270800U||
       p->command_guest>0x80400000U-1720||(p->command_guest&3U))return -1;
    T64VBootOverlayM621 *n=calloc(1,sizeof(*n));
    uint8_t *stream=malloc(8108),*decoded=malloc(7204);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!n||!stream||!decoded)goto done;
    uint8_t *cmd=n->commands;
    emit(&cmd,0x06000000,0x80045a48);emit(&cmd,0xba001402,0x00200000);
    emit(&cmd,0xba000e02,0x8000);emit(&cmd,0xe7000000,0);
    const unsigned counts[]={4,3,3,3,3,2};
    unsigned last_width=0;
    for(unsigned i=0;i<6;i++){
        uint8_t ptr[4],head[8],desc[16];rc=-1;
        if(t64v_rom_read(rom,0x80048184U-0x7ffff400U+i*16,desc,16)||
           t64v_rom_read(rom,0x80041f94U-0x7ffff400U+i*4,ptr,4))goto done;
        unsigned count=t64v_read_be32(desc),w=t64v_read_be32(desc+4),h=t64v_read_be32(desc+8);
        uint32_t dt=t64v_read_be32(desc+12),off=t64v_read_be32(ptr);
        if(count!=counts[i]||!w||w>216||!h||h>40||
           dt<0x80048064U||dt>0x80048184U-count*16||off>=rom->length||
           t64v_rom_read(rom,off,head,8))goto done;
        size_t size=t64v_read_be32(head)&0xffffffU,cap=8+size+(size+7)/8,got=0;
        if(head[0]<3||head[0]>5||size<4||size>7200||w*h>size-4||cap>8108||
           t64v_read_be16(head+4)!=(int)w||t64v_read_be16(head+6)!=(int)h)goto done;
        uint32_t a=p->source_guest[i];unsigned payload=(unsigned)size-4;
        if(a<0x80270808U||a>0x80400000U-payload||(a&3U)||
           (a-8<p->command_guest+1720&&p->command_guest<a+payload))goto done;
        for(unsigned j=0;j<i;j++)if(a-8<p->source_guest[j]+n->payload_bytes[j]&&p->source_guest[j]-8<a+payload)goto done;
        if(cap>rom->length-off)cap=rom->length-off;
        if(t64v_rom_read(rom,off,stream,cap)||t64v_alternate_atlas_lz_stream(stream,cap,decoded,7204,&got)||
           got!=size+4||t64v_read_be16(decoded+4)!=1)goto done;
        unsigned colors=t64v_read_be16(decoded+6);
        if(!colors||colors>256||size!=4+w*h+2*colors)goto done;
        n->payload_bytes[i]=payload;memcpy(n->source[i],decoded+8,payload);
        emit(&cmd,0xfd100000,a+w*h);emit(&cmd,0xe8000000,0);
        emit(&cmd,0xf5000100,0x07000000);emit(&cmd,0xe6000000,0);
        emit(&cmd,0xf0000000,0x073fc000);emit(&cmd,0xe7000000,0);
        for(unsigned j=0;j<count;j++){
            if(t64v_rom_read(rom,dt-0x7ffff400U+j*16,desc,16))goto done;
            unsigned x=t64v_read_be16(desc),y=t64v_read_be16(desc+2),dw=t64v_read_be16(desc+4),dh=t64v_read_be16(desc+6);
            unsigned mx=t64v_read_be16(desc+8),my=t64v_read_be16(desc+10),dx=t64v_read_be16(desc+12),dy=t64v_read_be16(desc+14);
            if(!dw||!dh||x+dw>w||y+dh>h||mx>15||my>15||dx>320||dy>240)goto done;
            uint32_t tile=0xf5080000U|(((dw+7)/8)<<9),mask=(mx<<4)|(my<<14);
            emit(&cmd,0xfd080000U|(w-1),a);emit(&cmd,tile,0x07000000|mask);
            emit(&cmd,0xe6000000,0);emit(&cmd,0xf4000000|xy(x,y),0x07000000|xy(x+dw-1,y+dh-1));
            emit(&cmd,tile,mask);emit(&cmd,0xf2000000|xy(x,y),xy(x+dw-1,y+dh-1));
            emit(&cmd,0xe4000000|xy(dx+dw-1,dy+dh-1),xy(dx,dy));
            emit(&cmd,0xb4000000,0);emit(&cmd,0xb3000000,0x10000400);
        }
        last_width=w;
    }
    emit(&cmd,0xfd080000U|(last_width-1),p->source_guest[5]);emit(&cmd,0xf5080200,0x07004030);
    emit(&cmd,0xe6000000,0);emit(&cmd,0xf4000000,0x0701c004);
    emit(&cmd,0xf5080200,0x4030);emit(&cmd,0xf2000000,0x1c004);
    emit(&cmd,0xe41d8328,0x0009c2cc);emit(&cmd,0xb4000000,0);emit(&cmd,0xb3000000,0x10000400);
    emit(&cmd,0xe4460328,0x0031c2cc);emit(&cmd,0xb4000000,0);emit(&cmd,0xb3000000,0x10000400);
    emit(&cmd,0xb8000000,0);
    if(cmd!=n->commands+1720)goto done;
    n->command_guest=p->command_guest;*out=*n;rc=0;
done:free(n);free(stream);free(decoded);return rc;
}
