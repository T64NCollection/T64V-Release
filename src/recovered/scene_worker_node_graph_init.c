#include "scene_worker_node_graph_init.h"
#include "scene_data_word_encode.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void write_be16(uint8_t *p,uint16_t v)
{
    p[0]=(uint8_t)(v>>8);
    p[1]=(uint8_t)v;
}
static void write_be32(uint8_t *p,uint32_t v)
{
    p[0]=(uint8_t)(v>>24);
    p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8);
    p[3]=(uint8_t)v;
}
static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
           ((uint32_t)p[2]<<8)|p[3];
}
int t64v_original_scene_node_graph_init(T64VOriginalSceneNodeGraphInit *state)
{
    T64VOriginalSceneNodeGraphInit staged;
    uint32_t src[573];
    uint32_t dst[573];
    uint32_t previous,owner,root,i,j,k,rotation;
    if(state==NULL)return -1;
    if(state->owner_global!=UINT32_C(0x800DEBA8) ||
       state->root_global!=UINT32_C(0x800DEBB0) ||
       state->owner_next!=state->root_global ||
       state->root_previous!=state->owner_global)return -1;
    for(i=0U;i<4U;i++) {
        uint32_t base=state->block_address[i];
        if(base==0U || (base&3U)!=0U ||
           base>UINT32_MAX-T64V_ORIGINAL_SCENE_NODE_BYTES)return -1;
        for(j=0U;j<i;j++) {
            uint32_t earlier=state->block_address[j];
            if(base<earlier+T64V_ORIGINAL_SCENE_NODE_BYTES &&
               earlier<base+T64V_ORIGINAL_SCENE_NODE_BYTES)return -1;
        }
        if(base<=state->root_global &&
           state->root_global<base+T64V_ORIGINAL_SCENE_NODE_BYTES)return -1;
        if(base<=state->owner_global &&
           state->owner_global<base+T64V_ORIGINAL_SCENE_NODE_BYTES)return -1;
    }
    staged=*state;
    /* Source first RNG v1&3 (0x8001CEC8), 4 times 4600B original
     * allocator+memset at 0x8001CED4..0x8001CF10. Allocation slot
     * rotates but original 4600B blocks remain attached to returns. */
    rotation=staged.first_random&3U;
    for(i=0U;i<4U;i++)memset(staged.block[i],0,4600U);
    owner=staged.owner_global;
    root=staged.root_global;
    previous=owner;
    for(i=0U;i<4U;i++) {
        /* Allocator writes each return to stack[(rotation+alloc_i)&3].
         * Later source iterates stack slots in 0,1,2,3 order. This is
         * the INVERSE rotation, not the allocation-time rotation. */
        uint32_t base_index=(i+4U-rotation)&3U;
        uint32_t address=staged.block_address[base_index];
        uint32_t random_bit=staged.node_random[i]&1U;
        uint32_t encoded_address=address+16U+random_bit*2292U;
        uint32_t decoded_address=address+16U+(random_bit^1U)*2292U;
        uint32_t enc_start=16U+random_bit*2292U;
        uint32_t dec_start=16U+(random_bit^1U)*2292U;
        uint8_t *node=staged.block[base_index];
        /* Original 0x8001CF5C/CF6C node two buffer-pointer words;
         * source 2292B source holds original index/meta. */
        write_be32(node+8U,encoded_address);
        write_be32(node+12U,decoded_address);
        /* Source SH at a3+802 and SW at a3+36, where a3 points
         * at the BUFFER HALF BASE, while source pointer is a3+16. */
        write_be16(node+dec_start-16U+802U,(uint16_t)i);
        write_be32(node+dec_start-16U+36U,UINT32_C(0x012C7535));
        for(j=0U;j<573U;j++)
            src[j]=read_be32(node+dec_start+4U*j);
        if(t64v_scene_data_word_encode(dst,src,2292U,573U)!=0)return -1;
        for(j=0U;j<573U;j++)
            write_be32(node+enc_start+4U*j,dst[j]);
        staged.source_table[i]=decoded_address;
        /* Original linked-list insertion source 0x8001CF88..0x8001CFC0:
         * root.prev prior -> prior.next new, new.prev prior,
         * new.next root, root.prev new. All owner graph links updated. */
        if(previous==owner)staged.owner_next=address;
        else {
            for(k=0U;k<4U;k++) {
                if(staged.block_address[k]==previous) {
                    write_be32(staged.block[k]+4U,address);
                    break;
                }
            }
            if(k==4U)return -1;
        }
        write_be32(node+0U,previous);
        write_be32(node+4U,root);
        staged.root_previous=address;
        previous=address;
    }
    *state=staged;
    return 0;
}
