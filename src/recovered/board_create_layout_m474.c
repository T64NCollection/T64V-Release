#include "board_create_layout_m474.h"
#include "board_rng.h"
#include "active_slot.h"
#include <string.h>
static int overlap(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y ||
           (x<y+bn && y<x+an);
}
int t64v_original_board_create_layout_m474(
    const T64VOriginalSetupStateM468 *setup,
    const T64VBoardCreatePrefixM471 *prefix,
    T64VBoardCreateSlotM472 *slot,T64VBoardCreateLayoutM474 *layout)
{
    uint8_t b[T64V_MARKED_ROWS_BOARD_BYTES],desc[44];
    uint32_t i,seed_a,seed_b,mask;
    int16_t count,player,mode,cat,target_a,target_b,width,x;
    int32_t off;
    if(!setup || !prefix || !slot || !layout ||
       overlap(slot,sizeof(*slot),setup,sizeof(*setup)) ||
       overlap(slot,sizeof(*slot),prefix,sizeof(*prefix)) ||
       overlap(slot,sizeof(*slot),layout,sizeof(*layout)) ||
       overlap(layout,sizeof(*layout),setup,sizeof(*setup)) ||
       overlap(layout,sizeof(*layout),prefix,sizeof(*prefix)))return -1;
    i=slot->index;
    count=t64v_read_be16(setup->scene+4U);
    if(i>=4U || count<0 || count>4 || slot->active_ordinal>i ||
       slot->stop_pc!=0x80012BA8U || !slot->current_board ||
       prefix->stop_pc!=0x80012AE4U || prefix->global_word>1U ||
       prefix->shared_random>65535U ||
       prefix->layout_pointer!=prefix->layout_table[(unsigned)count&3U] ||
       !prefix->layout_pointer || (prefix->layout_pointer&1U) ||
       prefix->layout_pointer>UINT32_MAX-16U ||
       slot->layout_record!=prefix->layout_pointer+4U*slot->active_ordinal ||
       layout->layout_record!=slot->layout_record ||
       slot->scratch_record!=UINT32_C(0x8004E470)+44U*i ||
       slot->inverse_seed!=~prefix->shared_random)return -1;
    memcpy(b,slot->boards[i],sizeof(b));
    if(b[0x314U]!=1U)return -1;
    player=t64v_read_be16(b+0x312U);
    mode=t64v_read_be16(b+0x2e8U);cat=t64v_read_be16(b+0x2e6U);
    mask=(uint32_t)(int32_t)t64v_read_be16(setup->scene+64U);
    if(!(mask&(UINT32_C(1)<<((uint32_t)player&31U))))return -1;
    memcpy(desc,layout->descriptors[i],sizeof(desc));
    if(t64v_original_controller_descriptor_clear(desc)!=0)return -1;
    t64v_board_seed_rng_pair((uint16_t)prefix->shared_random,&seed_a,&seed_b);
    b[0x315U]=1U;
    t64v_write_be32(b+0x14U,seed_a);t64v_write_be32(b+0x18U,seed_b);
    x=t64v_read_be16(layout->layout_be4);
    t64v_write_be16(b+0x376U,32);
    t64v_write_be16(b+0x31cU,x);t64v_write_be16(b+0x31eU,-32);
    t64v_write_be16(b+0x30eU,(int16_t)(count==2 &&
        (mask&((UINT32_C(1)<<((uint32_t)player&31U))-1U))==0U));
    if((count&3)!=1) {
        t64v_write_be16(b+0x2e2U,0);t64v_write_be16(b+0x32cU,0);
        t64v_write_be16(b+0x334U,0);t64v_write_be16(b+0x2eeU,0);
        t64v_write_be16(b+0x376U,30);
        width=t64v_read_be16(layout->layout_be4+2U);
        t64v_write_be16(b+0x374U,width);
        t64v_write_be16(b+0x31cU,(int16_t)(uint16_t)((int32_t)x-4*(int32_t)width));
        target_a=t64v_read_be16(b+0x302U);target_b=t64v_read_be16(b+0x306U);
        (void)t64v_find_other_active_slot(player,(uint16_t)mask,&target_a,&target_b);
        t64v_write_be16(b+0x302U,target_a);t64v_write_be16(b+0x306U,target_b);
    } else {
        t64v_write_be16(b+0x2e2U,1);t64v_write_be16(b+0x32cU,1);
        t64v_write_be16(b+0x334U,1);t64v_write_be16(b+0x2eeU,(int16_t)(mode==2));
        width=10;
        if(cat==1 && mode!=0) {
            off=106+64*(int32_t)player+3*(int32_t)mode;
            if(off<0 || (size_t)off>=sizeof(setup->scene))return -1;
            width=(int16_t)(setup->scene[off]<6U?10+2*setup->scene[off]:8);
        }
        t64v_write_be16(b+0x374U,width);
        t64v_write_be16(b+0x31cU,(int16_t)(uint16_t)((int32_t)x-40));
    }
    memcpy(slot->boards[i],b,sizeof(b));
    memcpy(layout->descriptors[i],desc,sizeof(desc));
    slot->stop_pc=0x80012CF8U;
    return 0;
}
