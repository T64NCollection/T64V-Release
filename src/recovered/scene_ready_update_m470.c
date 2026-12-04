#include "scene_ready_update_m470.h"
#include <string.h>
static int overlaps(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y ||
           (x<y+bn && y<x+an);
}
static int16_t lh(const uint8_t *s,unsigned i)
{
    return (int16_t)(uint16_t)(((uint16_t)s[i]<<8)|s[i+1U]);
}
int t64v_original_ready_update_m470(
    T64VOriginalSetupStateM468 *setup,
    const T64VOriginalSetupWorkerReportM469 *worker,
    T64VOriginalUpdateHandlerEntry *entry)
{
    T64VOriginalUpdateHandlerEntry next;
    int16_t active;
    if(!setup || !worker || !entry ||
       overlaps(setup,sizeof(*setup),worker,sizeof(*worker)) ||
       overlaps(setup,sizeof(*setup),entry,sizeof(*entry)) ||
       overlaps(worker,sizeof(*worker),entry,sizeof(*entry))) return -1;
    active=lh(setup->scene,20U);
    if((active!=5 && active!=7 && active!=9) ||
       worker->original_worker_latched!=1U ||
       worker->active_before!=active+1 ||
       worker->previous_active_after!=active+1 ||
       worker->active_after!=active ||
       worker->queued_before!=active || worker->requested_before!=active ||
       lh(setup->scene,18U)!=active+1 || lh(setup->scene,22U)!=active ||
       lh(setup->scene,24U)!=active || lh(setup->scene,26U)!=active+1 ||
       worker->submode_previous_after!=worker->submode_requested_before ||
       worker->submode_requested_after!=worker->submode_requested_before ||
       lh(setup->scene,68U)!=worker->submode_previous_after ||
       lh(setup->scene,70U)!=worker->submode_requested_after) return -1;
    next=*entry;
    memcpy(next.parent.source_scene_be64,setup->scene,64U);
    memcpy(next.parent.controller.controller_input64,setup->input,64U);
    if(t64v_original_update_handler_entry(&next)!=0) return -1;
    memcpy(setup->scene,next.parent.source_scene_be64,64U);
    memcpy(setup->input,next.parent.controller.controller_input64,64U);
    *entry=next;
    return 0;
}
