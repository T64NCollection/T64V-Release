#include "t64v_boot_repack_m616.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
int t64v_rom_boot_texture_source_m991(T64VRom *rom,unsigned index,T64VBootTextureSourceM991 *out)
{
    if(!rom||!rom->file||!rom->fully_verified||index>=184)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    uint8_t ptr[4];
    T64VBootTextureSourceM991 source;
    if(t64v_rom_read(rom,0x80041facU-0x7ffff400U+4*index,ptr,4))return -1;
    source.handle=t64v_read_be32(ptr);
    if(t64v_rom_read(rom,source.handle,source.header,sizeof(source.header)))return -1;
    *out=source;
    return 0;
}

int t64v_rom_boot_repack_from_source_m991(T64VRom *rom,unsigned index,
    const T64VBootTextureSourceM991 *source,T64VBootRepackM616 *out)
{
    if(!rom||!rom->file||!rom->fully_verified||index>=184)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {source,sizeof(*source)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    uint32_t h=source->handle;
    if(h>rom->length||sizeof(source->header)>rom->length-h)return -1;
    const uint8_t *head=source->header;
    unsigned w=t64v_read_be16(head+4),y=t64v_read_be16(head+6);
    size_t size=(size_t)head[1]*65536+head[2]*256+head[3];
    if(head[0]<3||head[0]>5||size<4||size>7348||!w||!y||w>56||y>122||
       w*y>size-4||(index>=26&&(w!=48||y!=48)))return -1;
    size_t cap=8+size+(size+7)/8;
    if(cap>rom->length-h)cap=rom->length-h;
    uint8_t *stream=malloc(cap),*decoded=malloc(size+4);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!decoded)goto done;
    size_t got=0;rc=-1;
    if(t64v_rom_read(rom,h,stream,cap)||memcmp(stream,head,sizeof(source->header))||
       t64v_alternate_atlas_lz_stream(stream,cap,decoded,size+4,&got)||got!=size+4||
       t64v_read_be16(decoded+4)!=1)goto done;
    /* All I/O and decode checks are complete, so publication cannot fail. */
    memset(out,0,sizeof(*out));
    out->handle=h;out->width=w;out->height=y;out->payload_bytes=(uint32_t)(size-4);
    memcpy(out->payload,decoded+8,size-4);
    if(index>=26){
        for(unsigned row=0;row<48;row++){
            memcpy(out->payload+row*32,decoded+8+row*48,32);
            memcpy(out->payload+1536+row*16,decoded+8+row*48+32,16);
        }
    }else if(y>=101){
        unsigned pos=0;
        for(unsigned x=0;x<w;x+=16){
            unsigned k=w-x<16?w-x:16;
            for(unsigned row=0;row<y;row++){
                memcpy(out->payload+pos,decoded+8+row*w+x,k);pos+=k;
            }
        }
    }
    rc=0;
done:free(decoded);free(stream);return rc;
}

int t64v_rom_boot_repack_m616(T64VRom *rom,unsigned index,T64VBootRepackM616 *out)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    T64VBootTextureSourceM991 source;
    int rc=t64v_rom_boot_texture_source_m991(rom,index,&source);
    return rc?rc:t64v_rom_boot_repack_from_source_m991(rom,index,&source,out);
}
