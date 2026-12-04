#include "scene_worker_resource_pairs.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void store32(uint8_t *p,uint32_t v)
{
    p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;
}
int t64v_original_scene_resource_rdp8(uint8_t *dst,uint32_t source_guest_address)
{
    if(dst==NULL || (source_guest_address&3U)!=0U)return -1;
    /* Authentic owner-ROM 0x8001CB10..0x8001CCAC, a2=8 (44 calls
     * in source init loop). Source writes 7 8B RDP command pairs;
     * width!=8 branch belongs to different caller paths and is not
     * claimed recovered here. The six pairs are independent of
     * texture bytes but retain the true guest source pointer. */
    store32(dst+0U,UINT32_C(0xFD100000));
    store32(dst+4U,source_guest_address);
    store32(dst+8U,UINT32_C(0xF5100000));
    store32(dst+12U,UINT32_C(0x0700C030));
    store32(dst+16U,UINT32_C(0xE6000000));
    store32(dst+20U,0U);
    store32(dst+24U,UINT32_C(0xF3000000));
    store32(dst+28U,UINT32_C(0x0703F400));
    store32(dst+32U,UINT32_C(0xF5100400));
    store32(dst+36U,UINT32_C(0x0000C030));
    store32(dst+40U,UINT32_C(0xF2000000));
    store32(dst+44U,UINT32_C(0x0001C01C));
    /* Final CC98..CCAC: B8000000/zero, exact 7th 8-byte command. */
    store32(dst+48U,UINT32_C(0xB8000000));
    store32(dst+52U,0U);
    return 0;
}
int t64v_original_scene_resource_pairs(T64VOriginalSceneResourcePairs *state)
{
    T64VOriginalSceneResourcePairs next;
    uint32_t row,column;
    if(state==NULL || (state->copied_base&3U)!=0U ||
       (state->command_base&3U)!=0U ||
       state->copied_base==0U || state->command_base==0U ||
       state->copied_base>UINT32_MAX-T64V_ORIGINAL_RESOURCE_DST_BYTES ||
       state->command_base>UINT32_MAX-T64V_ORIGINAL_RESOURCE_CMD_BYTES ||
       (state->copied_base<state->command_base+T64V_ORIGINAL_RESOURCE_CMD_BYTES &&
        state->command_base<state->copied_base+T64V_ORIGINAL_RESOURCE_DST_BYTES))
        return -1;
    for(row=0U;row<22U;row++)
        for(column=0U;column<2U;column++)
            if(state->source_address[row][column]==0U ||
               (state->source_address[row][column]&3U)!=0U)
                return -1;
    next=*state;
    for(row=0U;row<22U;row++) {
        for(column=0U;column<2U;column++) {
            uint32_t copy_offset=row*256U+column*128U;
            uint32_t cmd_offset=(row*2U+column)*56U;
            /* Original 800111A4 lookup yields these explicit source
             * bytes and guest pointer. 0x80027D10 JAL copies 128B,
             * 0x8001123C release is modeled as no caller-RAM change.
             * Original 0x8001CB10 produces 48B source graphics cmds. */
            memcpy(next.copied+copy_offset,
                   next.source_data[row][column],128U);
            next.command_table[row+22U*column]=
                next.command_base+cmd_offset;
            if(t64v_original_scene_resource_rdp8(
                 next.commands+cmd_offset,
                 next.copied_base+copy_offset)!=0)return -1;
        }
    }
    next.command_end=next.command_base+22U*2U*56U;
    *state=next;
    return 0;
}
