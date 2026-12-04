#include "scene_dispatch_linked_prefix.h"
#include <string.h>
static int find_node(const T64VOriginalSceneLinkedPrefix *s,uint32_t addr) {
    uint32_t i;
    for(i=0;i<s->node_count;i++)if(s->nodes[i].address==addr)return (int)i;
    return -1;
}
static int record(T64VOriginalSceneLinkedPrefix *s,uint32_t pc,uint32_t a0,uint32_t a1,uint32_t a2) {
    T64VOriginalSceneLinkedCall *c;
    if(s->call_count>=T64V_ORIGINAL_SCENE_PREFIX_MAX_EVENTS)return -1;
    c=&s->calls[s->call_count++];c->call_pc=pc;c->argument0=a0;
    c->argument1=a1;c->argument2=a2;return 0;
}
int t64v_original_scene_dispatch_linked_prefix(T64VOriginalSceneLinkedPrefix *s) {
    T64VOriginalSceneLinkedPrefix n;
    uint32_t i,ptr,next,visits=0;
    int index;
    if(!s || s->node_count==0U || s->node_count>T64V_ORIGINAL_SCENE_PREFIX_MAX_NODES ||
       !s->global_owner_address || (s->global_owner_address&3U) ||
       s->callback_override_root>1U)return -1;
    n=*s;
    for(i=0;i<n.node_count;i++) {
        if(!n.nodes[i].address || (n.nodes[i].address&3U) ||
           n.nodes[i].callback_override_next>1U)return -1;
        for(uint32_t j=0;j<i;j++)if(n.nodes[j].address==n.nodes[i].address)return -1;
        if(n.nodes[i].next && find_node(&n,n.nodes[i].next)<0)return -1;
        if(n.nodes[i].callback_override_next && n.nodes[i].callback_new_next &&
           find_node(&n,n.nodes[i].callback_new_next)<0)return -1;
    }
    if(find_node(&n,n.owner_root)<0 ||
       (n.callback_override_root && find_node(&n,n.callback_new_root)<0))return -1;
    n.call_count=0U;memset(n.calls,0,sizeof n.calls);
    /* Original first JAL0x8001F56C with LI a2,360 in delay slot. */
    if(record(&n,UINT32_C(0x8001f56c),UINT32_C(0x800dea20),UINT32_C(0x800de8b8),360U)!=0)return -1;
    if(n.callback_override_root)n.owner_root=n.callback_new_root;
    ptr=n.owner_root;
    index=find_node(&n,ptr);
    if(index<0)return -1;
    next=n.nodes[index].next;
    /* Source exits WITHOUT callback when initial +4(next) is null.
       When next nonzero, save it BEFORE original JAL0x1F598; after
       JAL restore the saved pointer despite any callback link edit. */
    while(next!=0U) {
        uint32_t saved_next=next;
        index=find_node(&n,ptr);
        if(index<0 || visits++>=n.node_count)return -1;
        if(record(&n,UINT32_C(0x8001f598),n.nodes[index].argument0,
           n.nodes[index].argument1,2292U)!=0)return -1;
        if(n.nodes[index].callback_override_next)
            n.nodes[index].next=n.nodes[index].callback_new_next;
        ptr=saved_next;index=find_node(&n,ptr);
        if(index<0)return -1;
        next=n.nodes[index].next;
    }
    *s=n;return 0;
}
