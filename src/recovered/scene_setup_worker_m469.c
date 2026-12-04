#include "scene_setup_worker_m469.h"
#include "scene4_original_phase_handoff.h"
#include <stdint.h>
#include <string.h>

static int overlap(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    if(an>UINTPTR_MAX-x ||bn>UINTPTR_MAX-y)return 1;
    return x<y+bn &&y<x+an;
}
static int16_t be16(const uint8_t *s,unsigned offset)
{
    return (int16_t)(uint16_t)(
         ((uint16_t)s[offset]<<8)|s[offset+1U]);
}
static void put16(uint8_t *s,unsigned offset,int16_t v)
{
    uint16_t n=(uint16_t)v;
    s[offset]=(uint8_t)(n>>8);
    s[offset+1U]=(uint8_t)n;
}
int t64v_original_setup_worker_latch_m469(
    T64VOriginalSetupStateM468 *state,
    const T64VOriginalSetupResultM468 *completed_stage3,
    T64VOriginalSetupWorkerReportM469 *out)
{
    T64VOriginalScene4PhaseHandoff phase;
    T64VOriginalSetupWorkerReportM469 report;
    uint8_t staged[360];
    int16_t active,queued,player;
    if(state==NULL ||completed_stage3==NULL ||out==NULL ||
       overlap(state,sizeof(*state),completed_stage3,
               sizeof(*completed_stage3)) ||
       overlap(state,sizeof(*state),out,sizeof(*out)) ||
       overlap(completed_stage3,sizeof(*completed_stage3),
               out,sizeof(*out)))
        return -1;
    active=be16(state->scene,20U);
    queued=be16(state->scene,22U);
    player=be16(state->scene,62U);
    /* Source M467 is a stage3 ACTIVE completion: source+20 is
     * still 6/8/10, original queued+22 and request+24 are
     * active-1 (5/7/9), and prior request+26 is old active.
     * Source stage3 internal +0x2A/+0x2C both remain3.
     */
    if((active!=6 &&active!=8 &&active!=10) ||
       queued!=active-1 ||
       be16(state->scene,24U)!=queued ||
       be16(state->scene,26U)!=active ||
       be16(state->scene,42U)!=3 ||
       be16(state->scene,44U)!=3 ||
       player<0 ||player>3 ||
       completed_stage3->prepare_calls!=1U ||
       completed_stage3->initialize_calls!=1U ||
       completed_stage3->downstream_calls!=3U ||
       completed_stage3->input_clears!=1U ||
       completed_stage3->actual_stage!=3 ||
       completed_stage3->requested_stage!=3 ||
       completed_stage3->stage3.callbacks!=3U ||
       completed_stage3->stage3.input_clears!=1U ||
       completed_stage3->stage3.active_phase!=active ||
       completed_stage3->stage3.queued_phase!=queued ||
       completed_stage3->stage3.finish.player!=player ||
       completed_stage3->stage3.finish.layout!=
           (uint16_t)be16(state->scene,38U))
        return -1;
    memcpy(staged,state->scene,sizeof(staged));
    phase.previous_field18=be16(staged,18U);
    phase.active_field20=active;
    phase.queued_field22=queued;
    phase.requested_field24=be16(staged,24U);
    phase.previous_request_field26=be16(staged,26U);
    phase.submode_field68=be16(staged,68U);
    phase.submode_field70=be16(staged,70U);
    memset(&report,0,sizeof(report));
    report.active_before=phase.active_field20;
    report.queued_before=phase.queued_field22;
    report.requested_before=phase.requested_field24;
    report.submode_previous_before=phase.submode_field68;
    report.submode_requested_before=phase.submode_field70;
    /* True old source code: 0x8001F5D8..0x8001F62C.
     * Only at this separately invoked worker does +22 become +20.
     * Original M299 also copies +70 to +68 and does NOT reset
     * submodes for new active5/7/9.
     */
    if(t64v_original_scene4_phase_latch(&phase)!=0 ||
       phase.previous_field18!=active ||
       phase.active_field20!=queued ||
       phase.submode_field68!=report.submode_requested_before ||
       phase.submode_field70!=report.submode_requested_before)
        return -1;
    put16(staged,18U,phase.previous_field18);
    put16(staged,20U,phase.active_field20);
    put16(staged,22U,phase.queued_field22);
    put16(staged,24U,phase.requested_field24);
    put16(staged,26U,phase.previous_request_field26);
    put16(staged,68U,phase.submode_field68);
    put16(staged,70U,phase.submode_field70);
    report.previous_active_after=phase.previous_field18;
    report.active_after=phase.active_field20;
    report.submode_previous_after=phase.submode_field68;
    report.submode_requested_after=phase.submode_field70;
    report.original_worker_latched=1U;
    memcpy(state->scene,staged,sizeof(staged));
    *out=report;
    return 0;
}
