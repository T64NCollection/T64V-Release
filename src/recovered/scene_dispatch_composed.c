#include "scene_dispatch_composed.h"
#include "scene_data_word_transform.h"
#include <stdint.h>

static int16_t be_upper(uint32_t w) {return (int16_t)(uint16_t)(w>>16);}
static int16_t be_lower(uint32_t w) {return (int16_t)(uint16_t)w;}
static uint32_t replace_upper(uint32_t w,int16_t v) {
    return (w&UINT32_C(0x0000ffff))|((uint32_t)(uint16_t)v<<16);
}
static uint32_t replace_lower(uint32_t w,int16_t v) {
    return (w&UINT32_C(0xffff0000))|(uint16_t)v;
}
int t64v_original_scene_dispatch_composed(T64VOriginalSceneDispatchComposed *s) {
    T64VOriginalSceneDispatchComposed n;
    uint32_t j,k;
    if(!s || s->linked.node_count==0U ||
        s->linked.node_count>T64V_ORIGINAL_SCENE_COMPOSED_LINK_ENTRIES ||
        s->linked.callback_override_root!=0U ||
        s->state.callback_override>1U)return -1;
    n=*s; /* Entire operation is atomic on any invalid virtual source input. */
    for(j=0;j<n.linked.node_count;j++) {
        if(j==T64V_ORIGINAL_SCENE_COMPOSED_NODES) {
            /* M351 real original graph = 4 physical node buffers plus
             * 0x800DEBB0 terminal sentinel. It has no 2292B data
             * buffer and its next==0; do not read node_input[4]. */
            if(n.linked.nodes[j].next!=0U ||
               n.linked.nodes[j].callback_override_next!=0U)return -1;
            continue;
        }
        {
            uint32_t src=T64V_ORIGINAL_SCENE_COMPOSED_LINK_SRC+
                j*T64V_ORIGINAL_SCENE_COMPOSED_NODE_STRIDE;
            uint32_t dst=T64V_ORIGINAL_SCENE_COMPOSED_LINK_DST+
                j*T64V_ORIGINAL_SCENE_COMPOSED_NODE_STRIDE;
            if(n.linked.nodes[j].argument0!=dst ||
               n.linked.nodes[j].argument1!=src ||
               n.linked.nodes[j].callback_override_next!=0U)return -1;
        }
    }
    if(t64v_original_scene_data_word_transform(n.scene_output,n.scene_input,360U,
            T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS)!=0)return -1;
    /* M76 reads 0x800DE800 after initial M77 transformation, then
       emits exact original ordered list-JAL arguments for each node. */
    if(t64v_original_scene_dispatch_linked_prefix(&n.linked)!=0)return -1;
    if(n.linked.call_count==0U || n.linked.call_count>
        T64V_ORIGINAL_SCENE_COMPOSED_NODES+1U)return -1;
    for(k=1;k<n.linked.call_count;k++) {
        const T64VOriginalSceneLinkedCall *call=&n.linked.calls[k];
        if(call->call_pc!=UINT32_C(0x8001f598) || call->argument2!=2292U)return -1;
        for(j=0;j<n.linked.node_count;j++) {
            if(call->argument0==n.linked.nodes[j].argument0 &&
                call->argument1==n.linked.nodes[j].argument1)break;
        }
        if(j>=T64V_ORIGINAL_SCENE_COMPOSED_NODES)return -1;
        if(t64v_original_scene_data_word_transform(n.node_output[j],n.node_input[j],2292U,
                T64V_ORIGINAL_SCENE_COMPOSED_LINK_WORDS)!=0)return -1;
    }
    /* The first real 360B transform writes DIRECTLY over original scene
       halfwords, before original 0x8001F5B4..0x8001F62C reads them.
       Original 0x800DEA20+0x12 => scene previous; +0x14/+0x16
       => current/next; +0x44/+0x46 => supplemental prev/current. */
    n.state.scene_previous=be_lower(n.scene_output[4]);
    n.state.scene_current=be_upper(n.scene_output[5]);
    n.state.scene_next=be_lower(n.scene_output[5]);
    n.state.supplemental_previous=be_upper(n.scene_output[17]);
    n.state.supplemental_current=be_lower(n.scene_output[17]);
    if(t64v_original_scene_dispatch_prelude(&n.state)!=0)return -1;
    n.scene_output[4]=replace_lower(n.scene_output[4],n.state.scene_previous);
    n.scene_output[5]=replace_upper(n.scene_output[5],n.state.scene_current);
    n.scene_output[5]=replace_lower(n.scene_output[5],n.state.scene_next);
    n.scene_output[17]=replace_upper(n.scene_output[17],n.state.supplemental_previous);
    n.scene_output[17]=replace_lower(n.scene_output[17],n.state.supplemental_current);
    *s=n;
    return 0;
}
