#include "scene_worker_workspace_init.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
int t64v_original_scene_workspace_init(T64VOriginalSceneWorkspaceInit *state)
{
    uint32_t a,b;
    uintptr_t p,q;
    if(state==NULL || state->allocation[0]==NULL ||
       state->allocation[1]==NULL ||
       state->allocation_capacity[0]<T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES ||
       state->allocation_capacity[1]<T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES)return -1;
    a=state->alloc_address[0];b=state->alloc_address[1];
    if(a==0U || b==0U || (a&3U)!=0U || (b&3U)!=0U ||
       a>UINT32_MAX-T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES ||
       b>UINT32_MAX-T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES ||
       (a<b+T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES &&
        b<a+T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES))return -1;
    p=(uintptr_t)state->allocation[0];q=(uintptr_t)state->allocation[1];
    if(p>UINTPTR_MAX-T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES ||
       q>UINTPTR_MAX-T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES ||
       (p<q+T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES &&
        q<p+T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES))return -1;
    /* Source 0x8001CFEC and 0x8001D010 publish both pointer+8
     * after separate 0x25808 allocations. These are ORIGINAL virtual
     * N64 addresses; never publish actual Vita pointers in source RAM. */
    /* Source 0x8001D020..0x8001D038 issues 4 SH 0xffff each loop,
     * with 19,200 source iterations. Full byte-equivalent 0xff fill. */
    memset(state->allocation[1]+8U,0xff,T64V_ORIGINAL_WORKSPACE_FILL_BYTES);
    state->workspace_global[0]=a+8U;
    state->workspace_global[1]=b+8U;
    return 0;
}
