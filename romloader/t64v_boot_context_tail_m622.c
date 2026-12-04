#include "t64v_boot_context_tail_m622.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static void emit(uint8_t **p,uint32_t a,uint32_t b)
{
    t64v_write_be32(*p,a);t64v_write_be32(*p+4,b);*p+=8;
}
static int load(T64VRom *rom,unsigned i,uint8_t *out)
{
    const uint32_t table[]={0x80041f8cU,0x80041f64U,0x80041f70U};
    unsigned size=i==2?28164:23044,w=i==2?128:160,h=i==2?216:72;
    uint8_t ptr[4],head[8];
    if(t64v_rom_read(rom,table[i]-0x7ffff400U,ptr,4))return -1;
    uint32_t off=t64v_read_be32(ptr);
    if(off>=rom->length||t64v_rom_read(rom,off,head,8)||head[0]!=5||
       (t64v_read_be32(head)&0xffffffU)!=size||
       t64v_read_be16(head+4)!=(int)w||t64v_read_be16(head+6)!=(int)h)return -1;
    size_t cap=8+size+(size+7)/8,got=0;
    if(cap>rom->length-off)cap=rom->length-off;
    uint8_t *stream=malloc(cap),*decoded=malloc(size+4);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!decoded)goto done;
    rc=-1;
    if(t64v_rom_read(rom,off,stream,cap)||t64v_alternate_atlas_lz_stream(stream,cap,decoded,size+4,&got)||
       got!=size+4||t64v_read_be32(decoded+4)!=(i==2?0x00010100U:0))goto done;
    memcpy(out,decoded+8,size-4);rc=0;
done:free(stream);free(decoded);return rc;
}
static void rgba(uint8_t *dst,uint8_t *cmd,const uint8_t *src,uint32_t guest)
{
    unsigned pos=0;
    emit(&cmd,0x06000000,0x80045a48);
    for(unsigned side=0;side<2;side++){
        unsigned w=side?32:128,step=side?64:16;
        for(unsigned y=0;y<72;y+=step){
            unsigned rows=72-y<step?72-y:step,mode=rows==8?3:side?6:4;
            uint32_t mask=(mode<<14)|(side?0x50U:0x70U),limit=w*rows-1;
            emit(&cmd,0xfd100000,guest+pos);emit(&cmd,0xf5100000,0x07000000|mask);
            emit(&cmd,0xe6000000,0);emit(&cmd,0xf3000000,0x07000000|(limit<<12)|(side?0x100U:0x40U));
            emit(&cmd,side?0xf5101000U:0xf5104000U,mask);
            emit(&cmd,0xf2000000,((w-1)<<14)|((rows-1)<<2));
            emit(&cmd,(side?0xe43bc000U:0xe433c000U)|((y+rows+71)*4),(side?0x00340000U:0x00140000U)|((y+72)*4));
            emit(&cmd,0xb4000000,0);emit(&cmd,0xb3000000,0x10000400);
            for(unsigned j=0;j<rows;j++){
                memcpy(dst+pos,src+(y+j)*320+(side?256:0),w*2);pos+=w*2;
            }
        }
    }
    emit(&cmd,0xb8000000,0);
}
static void indexed(T64VBootContextTailM622 *n,const uint8_t *src,const T64VBootContextTailPlanM622 *p)
{
    uint8_t *cmd=n->indexed_commands;
    memcpy(n->indexed,p->indexed_initial,sizeof(n->indexed));memcpy(n->palette,src+27648,512);
    unsigned pos=0;
    for(unsigned i=0;i<3;i++){
        unsigned height=i==2?56:80,dy=i==2?80:72;
        n->indexed_table[i]=p->command_guest[2]+(uint32_t)(cmd-n->indexed_commands);
        emit(&cmd,0x06000000,0x80046a48);
        for(unsigned y=0;y<height;y+=16){
            unsigned rows=height-y<16?height-y:16,mode=rows==8?3:4;
            uint32_t mask=i==2?(mode<<14)|0x70:0x10070;
            uint32_t limit=i==2?(rows*64-1):1023;
            emit(&cmd,0xfd100000,p->pixel_guest[2]+pos);emit(&cmd,0xf5100000,0x07000000|mask);
            emit(&cmd,0xe6000000,0);emit(&cmd,0xf3000000,0x07000000|(limit<<12)|0x80);
            emit(&cmd,0xf5082000,mask);emit(&cmd,0xf2000000,0x001fc000|((i==2?rows-1:15)*4));
            emit(&cmd,0xe436c000|((y+rows+dy-1)*4),0x00190000|((y+dy)*4));
            emit(&cmd,0xb4000000,0);emit(&cmd,0xb3000000,0x10000400);
            for(unsigned j=0;j<rows;j++){memcpy(n->indexed+pos,src+pos,120);pos+=128;}
        }
        emit(&cmd,0xb8000000,0);
    }
}
int t64v_rom_boot_context_tail_m622(T64VRom *rom,const T64VBootContextTailPlanM622 *p,T64VBootContextTailM622 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{p,sizeof(*p)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    uint32_t a[9],size[9];
    for(unsigned i=0;i<3;i++){
        a[3*i]=p->command_guest[i];size[3*i]=i==2?1056:520;
        a[3*i+1]=p->pixel_guest[i];size[3*i+1]=i==2?27648:23040;
        if(p->source_guest[i]<8)return -1;
        a[3*i+2]=p->source_guest[i]-8;size[3*i+2]=i==2?28168:23048;
    }
    for(unsigned i=0;i<9;i++){
        if(a[i]<0x80270800U||a[i]>0x80400000U-size[i]||(a[i]&3U))return -1;
        for(unsigned j=0;j<i;j++)if(a[i]<a[j]+size[j]&&a[j]<a[i]+size[i])return -1;
    }
    T64VBootContextTailM622 *n=calloc(1,sizeof(*n));uint8_t *src=malloc(28160);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!n||!src)goto done;
    for(unsigned i=0;i<3;i++){
        rc=load(rom,i,src);if(rc)goto done;
        if(i<2){rgba(n->rgba[i],n->rgba_commands[i],src,p->pixel_guest[i]);n->rgba_table[i]=p->command_guest[i];}
        else indexed(n,src,p);
        n->released[i]=p->source_guest[i];
    }
    *out=*n;rc=0;
done:free(src);free(n);return rc;
}
