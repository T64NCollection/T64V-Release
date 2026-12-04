#include "scene_dispatch_original_encode_producer.h"
#include "scene_dispatch_linked_prefix.h"
#include "scene_data_word_encode.h"
#include <stddef.h>
#include <stdint.h>

static int get_index(const T64VOriginalSceneLinkedPrefix *links,
                     uint32_t address)
{
    uint32_t i;
    for(i=0U;i<links->node_count;i++)
        if(links->nodes[i].address==address)return (int)i;
    return -1;
}
int t64v_original_scene_dispatch_encode_producer(
    T64VOriginalSceneDispatchComposed *state)
{
    T64VOriginalSceneDispatchComposed next;
    T64VOriginalSceneLinkedPrefix validated;
    uint32_t current,following,visits=0U;
    int index;
    if(state==NULL)return -1;
    next=*state;
    /* Original 2045C reads owner global 800DE800 and follows owner+4;
     * validate the existing virtual linked graph with M76, without
     * publishing any diagnostic call-list changes it may generate. */
    if(next.linked.callback_override_root!=0U ||
       next.linked.node_count==0U ||
       next.linked.node_count>T64V_ORIGINAL_SCENE_COMPOSED_LINK_ENTRIES)return -1;
    validated=next.linked;
    if(t64v_original_scene_dispatch_linked_prefix(&validated)!=0)return -1;
    current=next.linked.owner_root;
    while(1) {
        index=get_index(&next.linked,current);
        if(index<0 || visits++>=next.linked.node_count)return -1;
        following=next.linked.nodes[index].next;
        if(following==0U)break;
        /* Four data-bearing buffers; the fifth real owner-graph node
         * (root 0x800DEBB0) is a sentinel and MUST NOT be encoded. */
        if((uint32_t)index>=T64V_ORIGINAL_SCENE_COMPOSED_NODES)return -1;
        /* Original encode producer 0x80020474 LW a0,node+8 (DEST),
         * 0x80020478 LW a1,node+12 (SOURCE). This is the reverse of
         * M345 decode (a0=node+12, a1=node+8). */
        if(t64v_scene_data_word_encode(next.node_input[index],
               next.node_output[index],
               2292U,T64V_ORIGINAL_SCENE_COMPOSED_LINK_WORDS)!=0)return -1;
        current=following;
    }
    /* Original 0x800204A4/A8 and JAL 0x800204AC: scene decoded
     * 0x800DEA20 -> encoded 0x800DE8B8, a2=360 in JAL delay slot. */
    if(t64v_scene_data_word_encode(next.scene_input,next.scene_output,
         360U,T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS)!=0)return -1;
    *state=next;
    return 0;
}
