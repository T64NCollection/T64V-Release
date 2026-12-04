#include "scene_mode3_ready_m467.h"
#include "scene_state6810_downstream.h"
#include "scene4_original_phase_bridge.h"
#include "scene_input_clear.h"
#include <string.h>

static int overlap(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    if(an>UINTPTR_MAX-x ||bn>UINTPTR_MAX-y)return 1;
    return x<y+bn &&y<x+an;
}
static uint16_t u16(const uint8_t *p,unsigned off)
{
    return (uint16_t)(((uint16_t)p[off]<<8)|p[off+1]);
}
static int16_t s16(const uint8_t *p,unsigned off)
{
    return (int16_t)u16(p,off);
}
static void sh(uint8_t *p,unsigned off,int16_t value)
{
    uint16_t n=(uint16_t)value;
    p[off]=(uint8_t)(n>>8);p[off+1]=(uint8_t)n;
}
int t64v_original_stage3_finish_m467(
    uint8_t *scene,size_t scene_bytes,T64VOriginalStage3FinishM467 *out)
{
    T64VOriginalStage3FinishM467 r;
    unsigned base;
    int16_t x=0,y=0,w=0,h=0;
    if(scene==NULL ||scene_bytes!=360U ||out==NULL ||
       overlap(scene,scene_bytes,out,sizeof(*out)))return -1;
    memset(&r,0,sizeof(r));
    r.player=s16(scene,0x3eU);
    if(r.player<0 ||r.player>3)return -1;
    r.layout=u16(scene,0x26U);
    base=0x48U+64U*(unsigned)r.player;
    /* Source writes these even when the layout has no jump-table case. */
    scene[base+22U]=1U;
    sh(scene,base,1);
    scene[base+23U]=(uint8_t)r.player;
    switch(r.layout) {
    case 0:x=38;y=70;w=121;h=42;break;
    case 1:x=161;y=70;w=121;h=42;break;
    case 2:x=38;y=114;w=121;h=42;break;
    case 3:x=161;y=114;w=121;h=42;break;
    case 4:case 5:x=38;y=178;w=244;h=26;break;
    default:*out=r;return 0;
    }
    sh(scene,base+8U,h);sh(scene,base+6U,w);
    sh(scene,base+4U,y);sh(scene,base+2U,x);
    r.rectangle_written=1U;
    *out=r;
    return 0;
}
typedef struct {
    uint8_t scene[360];
    uint8_t input[64];
    T64VOriginalStage3ReadyM467 report;
    unsigned failed;
} Context;
static void invoke(void *opaque,int kind,
    T64VOriginalScene6810Entry *live,T64VOriginal6810Args a)
{
    Context *c=(Context*)opaque;
    T64VOriginalScene4PhaseBridge phase;
    static const int order[3]={
        T64V_6810_DS_INPUT_ACTIVE3,T64V_6810_DS_FINISH3,
        T64V_6810_DS_TRANSITION};
    if(c->failed)return;
    if(c->report.callbacks>=3U ||kind!=order[c->report.callbacks] ||
       a.a0!=(kind==T64V_6810_DS_TRANSITION ? 15U :
              UINT32_C(0x800DEA20))) {
        c->failed=1U;return;
    }
    /* M32's historical state view is 128B; retain the entire remaining
     * caller-owned 232B so players1..3 never lose their setup fields. */
    memcpy(c->scene,live->scene_ram,sizeof(live->scene_ram));
    if(kind==T64V_6810_DS_INPUT_ACTIVE3) {
        phase.source_field20=s16(c->scene,20U);
        phase.destination_field24=s16(c->scene,24U);
        phase.field28=s16(c->scene,28U);
        phase.field30=s16(c->scene,30U);
        if(t64v_original_scene4_phase_bridge(&phase)!=0) {
            c->failed=1U;return;
        }
        sh(c->scene,24U,phase.destination_field24);
        sh(c->scene,28U,phase.field28);
        sh(c->scene,30U,phase.field30);
    } else if(kind==T64V_6810_DS_FINISH3) {
        if(t64v_original_stage3_finish_m467(
            c->scene,sizeof(c->scene),&c->report.finish)!=0) {
            c->failed=1U;return;
        }
    } else {
        /* 0x8000E554 is M36's recovered input clear, not a graphics
         * notifier. Its four nested E4DC calls include bytes60..63. */
        memcpy(c->input,live->runtime_input,sizeof(live->runtime_input));
        if(t64v_original_four_slot_input_clear(c->input,15U)!=0) {
            c->failed=1U;return;
        }
        memcpy(live->runtime_input,c->input,sizeof(live->runtime_input));
        c->report.input_clears++;
    }
    memcpy(live->scene_ram,c->scene,sizeof(live->scene_ram));
    c->report.callbacks++;
}
int t64v_original_stage3_ready_m467(
    uint8_t *scene,size_t scene_bytes,uint8_t *input,size_t input_bytes,
    uint32_t *event,uint32_t flags,T64VOriginalStage3ReadyM467 *out)
{
    Context c;
    T64VOriginalScene6810Entry live;
    int16_t phase,player;
    int calls;
    if(scene==NULL ||scene_bytes!=360U ||input==NULL ||
       input_bytes!=64U ||event==NULL ||out==NULL ||
       overlap(scene,360U,input,64U) ||
       overlap(scene,360U,event,sizeof(*event)) ||
       overlap(scene,360U,out,sizeof(*out)) ||
       overlap(input,64U,event,sizeof(*event)) ||
       overlap(input,64U,out,sizeof(*out)) ||
       overlap(event,sizeof(*event),out,sizeof(*out)))return -1;
    phase=s16(scene,0x14U);player=s16(scene,0x3eU);
    if((phase!=6 &&phase!=8 &&phase!=10) ||
       s16(scene,0x18U)!=phase ||s16(scene,0x2aU)!=3 ||
       player<0 ||player>3 ||(flags&UINT32_C(0x4000))!=0U ||
       (flags&UINT32_C(0x9000))==0U)return -1;
    memset(&c,0,sizeof(c));memset(&live,0,sizeof(live));
    memcpy(c.scene,scene,360U);memcpy(c.input,input,64U);
    memcpy(live.scene_ram,scene,sizeof(live.scene_ram));
    memcpy(live.runtime_input,input,sizeof(live.runtime_input));
    live.global_event=*event;
    calls=t64v_original_scene6810_downstream(
        &live,T64V_SCENE6810_NEXT_MODE_DISPATCH,flags,0,invoke,&c);
    if(calls!=3 ||c.failed ||c.report.callbacks!=3U ||
       c.report.input_clears!=1U)return -1;
    memcpy(c.scene,live.scene_ram,sizeof(live.scene_ram));
    c.report.active_phase=s16(c.scene,20U);
    c.report.queued_phase=s16(c.scene,22U);
    memcpy(scene,c.scene,360U);memcpy(input,c.input,64U);
    *event=live.global_event;*out=c.report;
    return 0;
}
