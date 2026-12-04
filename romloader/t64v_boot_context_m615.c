#include "t64v_boot_context_m615.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/alternate_indexed_atlas_resource.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static int spans(const T64VBootContextPlanM615 *p)
{
    const uint32_t a[]={p->resource_guest[0],p->resource_guest[1],p->resource_guest[2],
        p->resource_guest[3],p->resource_guest[4],p->resource_guest[5],p->resource_guest[6],
        p->copy_guest,p->command_guest};
    const uint32_t size[]={2414,6528,6528,6528,6528,3072,4464,3200,560};
    for(unsigned i=0;i<9;i++){
        /* Include original resource allocation header; copy/command
         * addresses already identify their allocation starts. */
        uint32_t x=a[i]-(i<7?8U:0U);
        if((a[i]&3U)||a[i]<(i<7?0x80270808U:0x80270800U)||x<0x80270800U||a[i]>0x80400000U-size[i])return -1;
        for(unsigned j=0;j<i;j++)
            if(x<a[j]+size[j]&&a[j]-(j<7?8U:0U)<a[i]+size[i])return -1;
    }
    return 0;
}
static int load(T64VRom *rom,uint32_t table,unsigned w,unsigned h,
    size_t payload,int indexed,uint8_t *out,size_t bytes)
{
    uint8_t ptr[4],head[8];
    if(t64v_rom_read(rom,table-0x7ffff400U,ptr,4))return -1;
    uint32_t handle=t64v_read_be32(ptr);
    if(handle>=rom->length||t64v_rom_read(rom,handle,head,8))return -1;
    if(head[0]!=5||((size_t)head[1]*65536U+(size_t)head[2]*256U+head[3])!=payload||
       t64v_read_be16(head+4)!=(int)w||t64v_read_be16(head+6)!=(int)h)return -1;
    size_t cap=8+payload+(payload+7)/8;
    if(cap>rom->length-handle)cap=rom->length-handle;
    uint8_t *stream=malloc(cap),*decoded=malloc(payload+4);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!decoded)goto done;
    size_t n=0;rc=-1;
    if(t64v_rom_read(rom,handle,stream,cap)||
       t64v_alternate_atlas_lz_stream(stream,cap,decoded,payload+4,&n)||n!=payload+4)goto done;
    if(indexed==2){
        if(t64v_read_be16(decoded+4)!=1||t64v_read_be16(decoded+6)!=65||
           t64v_alternate_indexed_atlas_resource(decoded,n,out,bytes,0))goto done;
    }else{
        if(bytes!=payload-4||t64v_read_be16(decoded+4)!=(indexed?1:0))goto done;
        if(indexed==1&&t64v_read_be16(decoded+6)!=183)goto done;
        if(!indexed&&t64v_read_be16(decoded+6)!=0)goto done;
        memcpy(out,decoded+8,bytes);
    }
    rc=0;
done:free(decoded);free(stream);return rc;
}
static void command(uint8_t *p,uint32_t address,int large)
{
    uint32_t w[]={0xfd100000,address,0xf5100000,large?0x0700c050U:0x0700c020U,
        0xe6000000,0,0xf3000000,large?0x070bf156U:0x0701f800U,
        large?0xf5100c00U:0xf5100200U,large?0xc050U:0xc020U,
        0xf2000000,large?0x0005c01cU:0x0000c01cU,0xb8000000,0};
    for(unsigned i=0;i<14;i++)t64v_write_be32(p+4*i,w[i]);
}
int t64v_rom_boot_context_a_m615(T64VRom *rom,const T64VBootContextPlanM615 *p,T64VBootContextAM615 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{p,sizeof(*p)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||spans(p))return -1;
    T64VBootContextAM615 *n=calloc(1,sizeof(*n));uint8_t *atlas=malloc(4464);
    if(!n||!atlas){free(n);free(atlas);return T64V_ROM_ERR_MEMORY;}
    n->plan=*p;
    int rc=load(rom,0x80041f7cU,128,16,2418,1,n->glyph_payload,2414);
    if(rc)goto done;
    for(unsigned x=0;x<97;x++)for(unsigned y=0;y<16;y++)n->glyph[96-x][y]=n->glyph_payload[y*128+x];
    for(unsigned i=0;i<4;i++){
        rc=load(rom,0x80041f54U+4*i,48,68,6532,0,n->direct[i],6528);
        if(rc)goto done;
    }
    rc=load(rom,0x80041f78U,64,24,3076,0,n->direct_tail,3072);if(rc)goto done;
    rc=load(rom,0x80041f74U,93,24,2366,2,atlas,4464);if(rc)goto done;
    unsigned cursor=0;
    for(unsigned i=0;i<10;i++){
        n->command_table[i]=p->command_guest+i*56;
        command(n->commands+i*56,p->copy_guest+cursor,i>=2);
        unsigned x=i<2?i*8:((i-2)%4)*24,y=i<2?0:8+8*((i-2)/4);
        unsigned bytes=i<2?8:42,stride=i<2?8:48;
        for(unsigned row=0;row<8;row++){
            memcpy(n->copied+cursor,atlas+2*((y+row)*93+x),bytes);
            cursor+=stride;
        }
    }
    if(cursor!=3200){rc=-1;goto done;}
    n->released_guest=p->resource_guest[6];*out=*n;rc=0;
done:free(atlas);free(n);return rc;
}
int t64v_boot_context_b_pattern_m615(uint8_t out[2048])
{
    if(!out)return -1;
    for(unsigned y=0;y<32;y++)for(unsigned x=0;x<64;x++)out[y*64+x]=(uint8_t)((x+y)&31);
    return 0;
}
