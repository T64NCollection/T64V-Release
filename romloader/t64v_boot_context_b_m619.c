#include "t64v_boot_context_b_m619.h"
#include "t64v_boot_context_m615.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static void emit(uint8_t **p,uint32_t x,uint32_t y)
{
    t64v_write_be32(*p,x);t64v_write_be32(*p+4,y);*p+=8;
}
static void backdrop(uint8_t *out,uint32_t src)
{
    uint8_t *p=out;
    emit(&p,0xe7000000,0);emit(&p,0xba001402,0x00200000);
    emit(&p,0xb900031d,0x0f0a7200);emit(&p,0xfcffffff,0xfffcf279);
    emit(&p,0xba000e02,0x8000);emit(&p,0xfd100000,src+76800);
    emit(&p,0xe8000000,0);emit(&p,0xf5000100,0x07000000);
    emit(&p,0xe6000000,0);emit(&p,0xf0000000,0x073fc000);emit(&p,0xe7000000,0);
    for(unsigned y=0;y<240;y+=8){
        unsigned a=y*4,b=(y+7)*4;
        emit(&p,0xfd08013f,src);emit(&p,0xf5084000,0x0700c080);
        emit(&p,0xe6000000,0);emit(&p,0xf4000000|a,0x073fc000|b);
        emit(&p,0xf5084000,0xc080);emit(&p,0xf2000000|a,0x003fc000|b);
        emit(&p,0xe43fc000|b,a);emit(&p,0xb4000000,0);emit(&p,0xb3000000,0x10000400);
    }
    for(unsigned y=0;y<240;y+=32){
        unsigned a=y*4,b=(y+32>240?239:y+31)*4,mode=y+32>240?4:5;
        emit(&p,0xfd08013f,src);emit(&p,0xf5081000,0x07000060|(mode<<14));
        emit(&p,0xe6000000,0);emit(&p,0xf4400000|a,0x074fc000|b);
        emit(&p,0xf5081000,0x60|(mode<<14));emit(&p,0xf2400000|a,0x004fc000|b);
        emit(&p,0xe44fc000|b,0x00400000|a);emit(&p,0xb4000000,0);emit(&p,0xb3000000,0x10000400);
    }
    emit(&p,0xb8000000,0);
}
int t64v_rom_boot_context_b_m619(T64VRom *rom,const T64VBootContextBPlanM619 *p,T64VBootContextBM619 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{p,sizeof(*p)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||p->command_guest<0x80270800U||
       p->command_guest>0x80400000U-14160||(p->command_guest&3U))return -1;
    for(unsigned i=0;i<5;i++){
        uint32_t a=p->source_guest[i];
        if(a<0x80270808U||a>0x80400000U-77312||(a&3U)||
           (a-8<p->command_guest+14160&&p->command_guest<a+77312))return -1;
        for(unsigned j=0;j<i;j++)if(a-8<p->source_guest[j]+77312&&p->source_guest[j]-8<a+77312)return -1;
    }
    size_t size=77316,cap=8+size+(size+7)/8;
    T64VBootContextBM619 *n=calloc(1,sizeof(*n));uint8_t *stream=malloc(cap),*decoded=malloc(size+4);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!n||!stream||!decoded)goto done;
    rc=t64v_boot_context_b_pattern_m615(n->pattern);if(rc)goto done;
    for(unsigned i=0;i<5;i++){
        uint8_t ptr[4],head[8];rc=-1;
        if(t64v_rom_read(rom,0x80041d4cU-0x7ffff400U+i*4,ptr,4))goto done;
        uint32_t h=t64v_read_be32(ptr);
        if(h>=rom->length||t64v_rom_read(rom,h,head,8)||head[0]<3||head[0]>5||
           (t64v_read_be32(head)&0xffffffU)!=size||t64v_read_be16(head+4)!=320||t64v_read_be16(head+6)!=240)goto done;
        size_t avail=cap<rom->length-h?cap:rom->length-h,got=0;
        if(t64v_rom_read(rom,h,stream,avail)||t64v_alternate_atlas_lz_stream(stream,avail,decoded,size+4,&got)||
           got!=size+4||t64v_read_be32(decoded+4)!=0x00010100U)goto done;
        memcpy(n->source[i],decoded+8,77312);
        n->table[i]=p->command_guest+i*2832;
        backdrop(n->commands+i*2832,p->source_guest[i]);
    }
    *out=*n;rc=0;
done:free(decoded);free(stream);free(n);return rc;
}
