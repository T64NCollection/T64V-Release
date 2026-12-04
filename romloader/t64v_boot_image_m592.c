#include "t64v_boot_image_m592.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/alternate_atlas_lz_stream.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
int t64v_rom_boot_image_handle_m701(T64VRom *rom,uint32_t handle,int *large)
{
    if(!rom||!large||!rom->fully_verified)return -1;
    const uint32_t tables[]={0x80041d40U,0x80041d44U,0x80041d48U,0x8004228cU,
        0x80042290U,0x80042298U,0x8004229cU,0x800422a4U,0x800422a8U};
    uint8_t b[4];
    for(unsigned i=0;i<sizeof(tables)/sizeof(tables[0]);i++){
        int rc=t64v_rom_read(rom,tables[i]-0x7ffff400U,b,4);
        if(rc)return rc;
        if(t64v_read_be32(b)==handle){*large=1;return 0;}
    }
    *large=0;return 0;
}
int t64v_rom_boot_image_m592(T64VRom *rom,uint32_t handle,uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592])
{
    if(!rom||!rom->file||!rom->fully_verified||!pixels)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pixels,T64V_BOOT_IMAGE_BYTES_M592}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    int found;
    int status=t64v_rom_boot_image_handle_m701(rom,handle,&found);
    if(status)return status;
    if(!found||handle>=rom->length)return -1;
    /* Literal-only stream is the worst case: backrefs consume 2
     * bytes for at least 3 output bytes. Bound read and decode. */
    const size_t payload=T64V_BOOT_IMAGE_BYTES_M592+4U;
    size_t cap=8U+payload+(payload+7U)/8U;
    if(cap>rom->length-handle)cap=rom->length-handle;
    uint8_t *stream=malloc(cap),*decoded=malloc(payload+4U);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!decoded)goto done;
    rc=t64v_rom_read(rom,handle,stream,cap);
    if(rc)goto done;
    size_t n=0;rc=-1;
    if(cap<8||(stream[0]!=3&&stream[0]!=4&&stream[0]!=5)||
       (((size_t)stream[1]<<16)|((size_t)stream[2]<<8)|stream[3])!=payload||
       t64v_alternate_atlas_lz_stream(stream,cap,decoded,payload+4U,&n)||
       n!=payload+4U||t64v_read_be16(decoded)!=320||t64v_read_be16(decoded+2)!=240||
       t64v_read_be32(decoded+4)!=0)goto done;
    memcpy(pixels,decoded+8,T64V_BOOT_IMAGE_BYTES_M592);rc=0;
done:free(decoded);free(stream);return rc;
}
