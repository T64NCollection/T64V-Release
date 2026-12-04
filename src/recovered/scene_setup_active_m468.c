#include "scene_setup_active_m468.h"
#include "scene_prepare_pattern.h"
#include "scene_state6810_downstream.h"
#include "scene_input_clear.h"
#include <string.h>

static int16_t lh(const uint8_t *p,unsigned off)
{
    return (int16_t)(uint16_t)(((uint16_t)p[off]<<8)|p[off+1]);
}
static int overlap(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    if(an>UINTPTR_MAX-x ||bn>UINTPTR_MAX-y)return 1;
    return x<y+bn &&y<x+an;
}
int t64v_original_setup_initialize_m468(uint8_t *scene,size_t bytes)
{
    unsigned player,entry;
    int changed=0;
    if(scene==NULL ||bytes!=360U)return -1;
    for(player=0U;player<4U;player++) {
        unsigned base=0x48U+64U*player;
        for(entry=0U;entry<12U;entry++) {
            unsigned off=base+26U+3U*entry;
            if(scene[off]>=31U) {
                scene[off]=30U;
                scene[off+1U]=5U;
                changed++;
            }
        }
    }
    return changed;
}
typedef struct {
    T64VOriginalSetupStateM468 state;
    T64VOriginalSetupResultM468 report;
    unsigned failed;
} Context;
static void entry(void *opaque,int kind,
    T64VOriginalScene6810Entry *live,uint32_t a0,uint32_t a1)
{
    Context *c=(Context*)opaque;
    int changed;
    (void)a1;
    if(c->failed)return;
    if(kind==T64V_SCENE6810_ENTRY_PREPARE &&
       c->report.prepare_calls==0U &&c->report.initialize_calls==0U) {
        if(t64v_original_scene_prepare_pattern(c->state.prepare_control,
            c->state.prepare_masks,c->state.prepare_output)!=0) {
            c->failed=1U;return;
        }
        c->report.prepare_calls++;
    } else if(kind==T64V_SCENE6810_ENTRY_INITIALIZE &&
              a0==UINT32_C(0x800DEA20) &&
              c->report.prepare_calls==1U &&
              c->report.initialize_calls==0U) {
        memcpy(c->state.scene,live->scene_ram,sizeof(live->scene_ram));
        changed=t64v_original_setup_initialize_m468(c->state.scene,360U);
        if(changed<0) {c->failed=1U;return;}
        c->report.clamped_triplets=(unsigned)changed;
        memcpy(live->scene_ram,c->state.scene,sizeof(live->scene_ram));
        c->report.initialize_calls++;
    } else {
        /* Unsupported source negative-wait callback never publishes a
         * partial PREPARE/INITIALIZE result to the caller. */
        c->failed=1U;
    }
}
static int clear_input(void *opaque,uint32_t arg,
    uint8_t staged_scene[360],uint32_t *event)
{
    Context *c=(Context*)opaque;
    (void)staged_scene;(void)event;
    if(arg!=15U ||c->report.input_clears!=0U ||
       t64v_original_four_slot_input_clear(c->state.input,arg)!=0)return -1;
    c->report.input_clears++;
    return 0;
}
static void mode2(void *opaque,int kind,
    T64VOriginalScene6810Entry *live,T64VOriginal6810Args a)
{
    Context *c=(Context*)opaque;
    if(c->failed)return;
    if(kind!=T64V_6810_DS_INPUT_ACTIVE2 ||
       a.a0!=UINT32_C(0x800DEA20) ||c->report.downstream_calls!=0U) {
        c->failed=1U;return;
    }
    memcpy(c->state.scene,live->scene_ram,sizeof(live->scene_ram));
    c->state.event=live->global_event;
    if(t64v_original_mode2_confirm_m466(c->state.scene,360U,
        &c->state.event,clear_input,c,&c->report.stage2)!=0) {
        c->failed=1U;return;
    }
    memcpy(live->scene_ram,c->state.scene,sizeof(live->scene_ram));
    memcpy(live->runtime_input,c->state.input,sizeof(live->runtime_input));
    live->global_event=c->state.event;
    c->report.downstream_calls++;
}
int t64v_original_setup_active_m468(
    T64VOriginalSetupStateM468 *state,uint32_t flags,
    T64VOriginalSetupResultM468 *out)
{
    Context c;
    T64VOriginalScene6810Entry live;
    uint32_t effective=0;
    int next=0,calls;
    int16_t phase,requested,player;
    if(state==NULL ||out==NULL ||
       overlap(state,sizeof(*state),out,sizeof(*out)))return -1;
    phase=lh(state->scene,20U);requested=lh(state->scene,44U);
    player=lh(state->scene,62U);
    if((phase!=6 &&phase!=8 &&phase!=10) ||
       lh(state->scene,24U)!=phase ||
       (requested!=2 &&requested!=3) ||player<0 ||player>3)return -1;
    memset(&c,0,sizeof(c));memset(&live,0,sizeof(live));
    c.state=*state;
    memcpy(live.scene_ram,state->scene,sizeof(live.scene_ram));
    memcpy(live.runtime_input,state->input,sizeof(live.runtime_input));
    live.global_event=state->event;
    calls=t64v_original_scene6810_entry(
        &live,flags,entry,&c,&next,&effective);
    if(calls!=2 ||c.failed ||next!=T64V_SCENE6810_NEXT_MODE_DISPATCH ||
       c.report.prepare_calls!=1U ||c.report.initialize_calls!=1U ||
       (effective&UINT32_C(0x4000))!=0U ||
       (effective&UINT32_C(0x9000))==0U)return -1;
    memcpy(c.state.scene,live.scene_ram,sizeof(live.scene_ram));
    c.state.event=live.global_event;
    c.report.actual_stage=lh(c.state.scene,42U);
    c.report.effective_flags=effective;
    if(c.report.actual_stage==2) {
        calls=t64v_original_scene6810_downstream(
            &live,next,effective,0,mode2,&c);
        if(calls!=1 ||c.failed ||c.report.downstream_calls!=1U ||
           c.report.input_clears!=1U)return -1;
        memcpy(c.state.scene,live.scene_ram,sizeof(live.scene_ram));
        c.state.event=live.global_event;
    } else if(c.report.actual_stage==3) {
        if(t64v_original_stage3_ready_m467(c.state.scene,360U,
            c.state.input,64U,&c.state.event,effective,&c.report.stage3)!=0)
            return -1;
        c.report.downstream_calls=c.report.stage3.callbacks;
        c.report.input_clears=c.report.stage3.input_clears;
    } else return -1;
    c.report.requested_stage=lh(c.state.scene,44U);
    *state=c.state;*out=c.report;
    return 0;
}
