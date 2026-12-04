#include "t64v_boot_icons_m620.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/alternate_indexed_atlas_resource.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static int load(T64VRom *rom,unsigned index,uint8_t *out)
{
    const uint32_t table[]={0x80041d60U,0x80041f80U,0x80041f84U,0x80041f88U};
    const unsigned width[]={176,16,8,8},height[]={64,17,10,10},colors[]={200,15,6,6};
    const unsigned w=width[index],h=height[index],c=colors[index],size=4+w*h+2*c;
    uint8_t ptr[4],head[8];
    if(t64v_rom_read(rom,table[index]-0x7ffff400U,ptr,4))return -1;
    uint32_t off=t64v_read_be32(ptr);
    if(off>=rom->length||t64v_rom_read(rom,off,head,8)||head[0]<3||head[0]>5||
       (t64v_read_be32(head)&0xffffffU)!=size||t64v_read_be16(head+4)!=(int)w||
       t64v_read_be16(head+6)!=(int)h)return -1;
    size_t cap=8+size+(size+7)/8,got=0;
    if(cap>rom->length-off)cap=rom->length-off;
    uint8_t *stream=malloc(cap),*decoded=malloc(size+4);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!decoded)goto done;
    rc=-1;
    if(t64v_rom_read(rom,off,stream,cap)||t64v_alternate_atlas_lz_stream(stream,cap,decoded,size+4,&got)||
       got!=size+4||t64v_read_be16(decoded+4)!=1||t64v_read_be16(decoded+6)!=(int)c)goto done;
    if(!index)memcpy(out,decoded+8,size-4);
    else if(t64v_alternate_indexed_atlas_resource(decoded,got,out,w*h*2,0))goto done;
    rc=0;
done:free(stream);free(decoded);return rc;
}
int t64v_rom_boot_icons_m620(T64VRom *rom,const T64VBootIconsPlanM620 *p,T64VBootIconsM620 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{p,sizeof(*p)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    uint32_t a[]={p->command_guest,p->pixel_guest,p->retained_guest,p->source_guest[0],p->source_guest[1],p->source_guest[2]};
    uint32_t sz[]={192,864,11664,544,160,160};
    for(unsigned i=0;i<6;i++){
        if(a[i]<0x80270800U+(i>=2?8U:0U)||(a[i]&3U)||a[i]>0x80400000U-sz[i])return -1;
        for(unsigned j=0;j<i;j++)if(a[i]-(i>=2?8U:0U)<a[j]+sz[j]&&a[j]-(j>=2?8U:0U)<a[i]+sz[i])return -1;
    }
    T64VBootIconsM620 *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    int rc=load(rom,0,n->retained);if(rc)goto done;
    n->retained_guest=p->retained_guest;
    unsigned offset=0;
    for(unsigned i=0;i<3;i++){
        rc=load(rom,i+1,n->pixels+offset);if(rc)goto done;
        n->table[i]=p->command_guest+i*64;n->released[i]=p->source_guest[i];
        uint32_t w[]={0x06000000,0x80045a48,0xfd100000,p->pixel_guest+offset,
            0xf5100000,i?0x07010030U:0x07014040U,0xe6000000,0,
            0xf3000000,i?0x0704f400U:0x0710f200U,i?0xf5100400U:0xf5100800U,
            i?0x10030U:0x14040U,0xf2000000,i?0x1c024U:0x3c040U,0xb8000000,0};
        for(unsigned j=0;j<16;j++)t64v_write_be32(n->commands+i*64+j*4,w[j]);
        offset+=i?160:544;
    }
    *out=*n;
done:free(n);return rc;
}
