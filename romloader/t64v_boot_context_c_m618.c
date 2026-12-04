#include "t64v_boot_context_c_m618.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/alternate_indexed_atlas_resource.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static int load(T64VRom *rom,unsigned i,uint8_t *out)
{
    unsigned w=i?80:256,h=i?8:64,size=i?662:16420,bytes=w*h*2;
    uint8_t word[4],head[8];
    if(t64v_rom_read(rom,0x80041f4cU-0x7ffff400U+4*i,word,4))return -1;
    uint32_t off=t64v_read_be32(word);
    if(off>=rom->length||t64v_rom_read(rom,off,head,8)||
        head[0]!=(i?4:5)||((unsigned)head[1]*65536U+head[2]*256U+head[3])!=size||
        t64v_read_be16(head+4)!=(int)w||t64v_read_be16(head+6)!=(int)h)return -1;
    size_t cap=8+size+(size+7)/8,got=0;
    if(cap>rom->length-off)cap=rom->length-off;
    uint8_t *stream=malloc(cap),*decoded=malloc(size+4);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!decoded)goto done;
    rc=-1;
    if(t64v_rom_read(rom,off,stream,cap)||t64v_alternate_atlas_lz_stream(stream,cap,decoded,size+4,&got)||
       got!=size+4||t64v_read_be16(decoded+4)!=1||t64v_read_be16(decoded+6)!=(i?9:16)||
       t64v_alternate_indexed_atlas_resource(decoded,got,out,bytes,0))goto done;
    rc=0;
done:free(decoded);free(stream);return rc;
}
static void cmd(uint8_t *dst,uint32_t guest,unsigned small)
{
    uint32_t w[]={0xfd100000,guest,0xf5100000,small?0x0700c030U:0x07010040U,
        0xe6000000,0,0xf3000000,small?0x0703f400U:0x070ff200U,
        small?0xf5100400U:0xf5100800U,small?0xc030U:0x10040U,
        0xf2000000,small?0x1c01cU:0x3c03cU,0xb8000000,0};
    for(unsigned i=0;i<14;i++)t64v_write_be32(dst+4*i,w[i]);
}
int t64v_rom_boot_context_c_m618(T64VRom *rom,const T64VBootContextCPlanM618 *p,T64VBootContextCM618 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{p,sizeof(*p)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    uint32_t a[]={p->pixels[0],p->commands[0],p->pixels[1],p->commands[1],p->source[0],p->source[1]};
    uint32_t sz[]={20480,2240,1280,560,32768,1280};
    for(unsigned i=0;i<6;i++){
        if(a[i]<0x80270800U+(i>=4?8U:0U)||(a[i]&3U)||a[i]>0x80400000U-sz[i])return -1;
        for(unsigned j=0;j<i;j++)
            if(a[i]-(i>=4?8U:0U)<a[j]+sz[j]&&a[j]-(j>=4?8U:0U)<a[i]+sz[i])return -1;
    }
    T64VBootContextCM618 *n=calloc(1,sizeof(*n));uint8_t *pixels=malloc(32768);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!n||!pixels)goto done;
    rc=load(rom,0,pixels);if(rc)goto done;
    for(unsigned i=0;i<40;i++){
        unsigned y=i<16?0:i<26?16:i<36?32:48;
        unsigned x=(i-(i<16?0:i<26?16:i<36?26:36))*16;
        for(unsigned j=0;j<16;j++)memcpy(n->large+i*512+j*32,pixels+2*((y+j)*256+x),32);
        n->large_table[i]=p->commands[0]+i*56;cmd(n->large_cmd+i*56,p->pixels[0]+i*512,0);
    }
    rc=load(rom,1,pixels);if(rc)goto done;
    for(unsigned i=0;i<10;i++){
        for(unsigned j=0;j<8;j++)memcpy(n->small+i*128+j*16,pixels+2*(j*80+i*8),16);
        n->small_table[i]=p->commands[1]+i*56;cmd(n->small_cmd+i*56,p->pixels[1]+i*128,1);
    }
    memcpy(n->released,p->source,sizeof(n->released));*out=*n;rc=0;
done:free(pixels);free(n);return rc;
}
