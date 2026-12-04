#include "t64v_boot_tables_m617.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static int boot_tables(T64VRom *rom,const uint32_t guest[184],
    const T64VBootTextureSourceM991 *sources,T64VBootTablesM617 *out)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {guest,184*sizeof(*guest)},{sources,sources?184*sizeof(*sources):0},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,5))return -1;
    T64VBootTablesM617 *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    int rc=0;
    for(unsigned i=0;i<184;i++){
        if(guest[i]<0x80270808U||guest[i]>0x80400000U||(guest[i]&3U)){rc=-1;break;}
        rc=sources?t64v_rom_boot_repack_from_source_m991(rom,i,&sources[i],&n->texture[i]):
            t64v_rom_boot_repack_m616(rom,i,&n->texture[i]);
        if(rc)break;
        uint32_t len=n->texture[i].payload_bytes;
        if(len>0x80400000U-guest[i]){rc=-1;break;}
        for(unsigned j=0;j<i;j++)if(guest[i]-8<guest[j]+n->texture[j].payload_bytes&&guest[j]-8<guest[i]+len){rc=-1;break;}
        if(rc)break;
        n->guest[i]=guest[i];
    }
    if(!rc)*out=*n;
    free(n);return rc;
}
int t64v_rom_boot_tables_m617(T64VRom *rom,const uint32_t guest[184],T64VBootTablesM617 *out)
{
    return boot_tables(rom,guest,NULL,out);
}
int t64v_rom_boot_tables_from_sources_m991(T64VRom *rom,const uint32_t guest[184],
    const T64VBootTextureSourceM991 sources[184],T64VBootTablesM617 *out)
{
    if(!sources)return -1;
    return boot_tables(rom,guest,sources,out);
}
int t64v_rom_boot_atlas_m617(T64VRom *rom,const T64VBootAtlasPlanM617 *p,T64VBootAtlasM617 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{p,sizeof(*p)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    const uint32_t a[]={p->commands_guest,p->strip_guest,p->linear_guest,p->source_guest};
    const uint32_t sz[]={176,9576,9576,13272};
    for(unsigned i=0;i<4;i++){
        if(a[i]<0x80270800U+(i==3?8U:0U)||(a[i]&3U)||a[i]>0x80400000U-sz[i])return -1;
        for(unsigned j=0;j<i;j++)if(a[i]-(i==3?8U:0U)<a[j]+sz[j]&&a[j]<a[i]+sz[i])return -1;
    }
    uint8_t ptr[4],head[8];
    if(t64v_rom_read(rom,0x80041f90U-0x7ffff400U,ptr,4))return -1;
    uint32_t h=t64v_read_be32(ptr);
    if(h>=rom->length||t64v_rom_read(rom,h,head,8)||head[0]!=5||t64v_read_be32(head)!=0x050033dcU||
       t64v_read_be16(head+4)!=84||t64v_read_be16(head+6)!=79)return -1;
    size_t size=13276,cap=8+size+(size+7)/8,got=0;
    if(cap>rom->length-h)cap=rom->length-h;
    uint8_t *stream=malloc(cap),*decoded=malloc(size+4);
    T64VBootAtlasM617 *n=calloc(1,sizeof(*n));
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!decoded||!n)goto done;
    rc=-1;
    if(t64v_rom_read(rom,h,stream,cap)||t64v_alternate_atlas_lz_stream(stream,cap,decoded,size+4,&got)||
        got!=size+4||t64v_read_be32(decoded+4))goto done;
    memcpy(n->linear,decoded+8,9576);
    for(unsigned y=0;y<21;y++)memcpy(n->linear+5716+y*168,decoded+8+9578+y*168,160);
    unsigned cursor=0,cp=0;
    for(unsigned i=0;i<3;i++){
        unsigned w=i==2?20:32,x=i*32,line=w/4,limit=w*57-1;
        n->table[i]=p->commands_guest+cp;
        if(!i){t64v_write_be32(n->commands+cp,0x06000000);t64v_write_be32(n->commands+cp+4,0x80045a48);cp+=8;}
        uint32_t cmd[]={0xfd100000,p->strip_guest+cursor,0xf5100000,0x07018050,0xe6000000,0,
            0xf3000000,0x07000000U|(limit<<12)|((line+2047)/line),
            0xf5100000U|(((w*2+7)/8)<<9),0x00018050,0xf2000000,((w-1)<<14)|0xe0,0xb8000000,0};
        for(unsigned j=0;j<14;j++)t64v_write_be32(n->commands+cp+4*j,cmd[j]);
        cp+=56;
        for(unsigned y=0;y<57;y++){memcpy(n->strip+cursor,n->linear+168*y+2*x,w*2);cursor+=w*2;}
    }
    if(cursor!=9576||cp!=176)goto done;
    n->released_guest=p->source_guest;*out=*n;rc=0;
done:free(n);free(decoded);free(stream);return rc;
}
