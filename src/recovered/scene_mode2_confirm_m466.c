#include "scene_mode2_confirm_m466.h"
#include <stdint.h>
#include <string.h>

static int alias(const void *a,size_t na,const void *b,size_t nb)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    if(na>UINTPTR_MAX-x || nb>UINTPTR_MAX-y)return 1;
    return x<y+nb && y<x+na;
}
static int16_t read16(const uint8_t *s,unsigned off)
{
    return (int16_t)(uint16_t)(((uint16_t)s[off]<<8)|s[off+1]);
}
static void store16(uint8_t *s,unsigned off,int16_t value)
{
    uint16_t n=(uint16_t)value;
    s[off]=(uint8_t)(n>>8);
    s[off+1]=(uint8_t)n;
}
int t64v_original_mode2_confirm_m466(
    uint8_t *scene,size_t scene_bytes,uint32_t *event,
    T64VOriginalMode2NotifierM466 notify,void *opaque,
    T64VOriginalMode2ConfirmResultM466 *out)
{
    uint8_t staged[360];
    uint32_t e;
    T64VOriginalMode2ConfirmResultM466 report;
    int16_t stage;
    if(scene==NULL ||scene_bytes!=360U ||event==NULL ||
       notify==NULL ||out==NULL ||
       alias(scene,scene_bytes,event,sizeof(*event)) ||
       alias(scene,scene_bytes,out,sizeof(*out)) ||
       alias(event,sizeof(*event),out,sizeof(*out)))
        return -1;
    memcpy(staged,scene,sizeof(staged));
    e=*event;
    memset(&report,0,sizeof(report));
    report.scene_stage_before=read16(staged,0x2aU);
    report.event_before=e;
    report.notifier_argument=15U;
    /* Original PC0x8001E0A4 JAL 0x8000E554, with A0=15 in
     * the original delay slot PC0x8001E0A8. Any notifier scene
     * edits occur BEFORE PC0x8001E0B8 LH stage+0x2A.
     */
    if(notify(opaque,15U,staged,&e)!=0)return -1;
    report.notifier_count=1U;
    stage=read16(staged,0x2aU);
    report.scene_stage_after_notifier=stage;
    report.requested_stage_after=(int16_t)(uint16_t)((int32_t)stage+1);
    /* Original PC0x8001E0C0 SH stage+0x2C. */
    store16(staged,0x2cU,report.requested_stage_after);
    /* Original PC0x8001E0D0 ORI event|0x800, and its
     * SW occurs in original JR delay slot PC0x8001E0D8.
     */
    e|=UINT32_C(0x800);
    report.event_after=e;
    memcpy(scene,staged,sizeof(staged));
    *event=e;
    *out=report;
    return 0;
}
