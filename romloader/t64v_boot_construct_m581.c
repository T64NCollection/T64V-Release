#include "t64v_boot_construct_m581.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>

typedef struct {uint32_t base,size;} GuestRange;
static int guest_layout(const T64VBootPlanM581 *p)
{
    GuestRange ranges[8]={
        {p->resources->copied_base,T64V_ORIGINAL_RESOURCE_DST_BYTES},
        {p->resources->command_base,T64V_ORIGINAL_RESOURCE_CMD_BYTES},
        {p->node_address[0],4600},{p->node_address[1],4600},
        {p->node_address[2],4600},{p->node_address[3],4600},
        {p->workspace_address[0],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},
        {p->workspace_address[1],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES}};
    /* Bounded guest arena above original heap context, below 4MiB RAM
     * end. This is an integration safety policy, not allocator recovery. */
    for(unsigned i=0;i<8;i++){
        uint32_t a=ranges[i].base,n=ranges[i].size;
        if((a&3U)||a<0x80270800U||a>0x80400000U-n)return -1;
        for(unsigned j=0;j<i;j++)
            if(a<ranges[j].base+ranges[j].size&&ranges[j].base<a+n)return -1;
    }
    for(unsigned i=0;i<22;i++)for(unsigned j=0;j<2;j++){
        uint32_t a=p->resources->source_address[i][j];
        if(!a||(a&3U)||a>UINT32_MAX-128U)return -1;
        for(unsigned k=0;k<8;k++)
            if(a<ranges[k].base+ranges[k].size&&ranges[k].base<a+128U)return -1;
    }
    return 0;
}
int t64v_rom_boot_construct_m581(T64VRom *rom,const T64VBootPlanM581 *p,
    T64VOriginalInitHook hook,void *ctx,T64VBootRuntimeM581 *out)
{
    if(!rom||!rom->file||!rom->fully_verified||!p||!hook||!out||!p->resources)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {p,sizeof(*p)},{p->resources,sizeof(*p->resources)},{out,sizeof(*out)},
        {p->workspace_initial[0],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},
        {p->workspace_initial[1],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0]))||guest_layout(p))return -1;
    T64VBootRuntimeM581 *n=calloc(1,sizeof(*n));
    if(!n)return T64V_ROM_ERR_MEMORY;
    int rc=-1;
    if(t64v_original_scene_worker_init_head(&n->head,hook,ctx))goto done;
    if(t64v_read_be16(n->head.live+20)!=0||t64v_read_be16(n->head.live+24)!=0||
       n->head.owner_global!=0x800DEBA8U||n->head.root_global!=0x800DEBB0U||
       n->head.owner_word0||n->head.root_next)goto done;
    n->resources=*p->resources;
    if(t64v_original_scene_resource_pairs(&n->resources))goto done;
    n->graph.first_random=p->first_random;
    memcpy(n->graph.node_random,p->node_random,sizeof(n->graph.node_random));
    memcpy(n->graph.block_address,p->node_address,sizeof(n->graph.block_address));
    n->graph.owner_global=n->head.owner_global;n->graph.root_global=n->head.root_global;
    n->graph.owner_next=n->head.owner_next;n->graph.root_previous=n->head.root_word0;
    if(t64v_original_scene_node_graph_init(&n->graph))goto done;
    T64VOriginalSceneWorkspaceInit w={0};
    for(unsigned i=0;i<2;i++){
        memcpy(n->workspace[i],p->workspace_initial[i],sizeof(n->workspace[i]));
        w.alloc_address[i]=p->workspace_address[i];
        w.allocation[i]=n->workspace[i];w.allocation_capacity[i]=sizeof(n->workspace[i]);
    }
    if(t64v_original_scene_workspace_init(&w))goto done;
    memcpy(n->workspace_global,w.workspace_global,sizeof(n->workspace_global));
    n->worker=p->initial_worker;
    memcpy(n->worker.scene,n->head.live,sizeof(n->worker.scene));
    *out=*n;rc=0;
done:free(n);return rc;
}
