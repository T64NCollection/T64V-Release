#include "scene_state6810_downstream.h"

#define SCENE_PTR UINT32_C(0x800DEA20)
#define WORK_PTR UINT32_C(0x800DEA68)

static T64VOriginal6810Args args(
    uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3) {
    T64VOriginal6810Args x={a0,a1,a2,a3};
    return x;
}
static void call(
    T64VOriginal6810DownstreamInvoke callback,void *opaque,
    T64VOriginalScene6810Entry *s,int kind,
    T64VOriginal6810Args a) {
    callback(opaque,kind,s,a);
}
static int indexed(
    const T64VOriginalScene6810Entry *s,int start,
    int16_t *out) {
    int32_t offset;
    int16_t index=t64v_scene6810_read_s16(s,0x28);
    offset=(int32_t)start+(int32_t)index*2;
    if(offset<0 || offset>126)return -1;
    *out=t64v_scene6810_read_s16(s,(unsigned)offset);
    return 0;
}
static void finish(
    T64VOriginalScene6810Entry *s,
    T64VOriginal6810DownstreamInvoke callback,
    void *opaque,int *count) {
    int16_t current=t64v_scene6810_read_s16(s,0x14);
    int16_t desired=t64v_scene6810_read_s16(s,0x18);
    if(current==desired)return;
    t64v_scene6810_write_s16(s,0x1a,current);
    /* Original JAL delay slot stores desired at0xEA36
     * BEFORE original external transition callback.
     */
    t64v_scene6810_write_s16(s,0x16,desired);
    call(callback,opaque,s,T64V_6810_DS_TRANSITION,
         args(15,0,0,0));
    (*count)++;
}
static void advance(
    T64VOriginalScene6810Entry *s,
    T64VOriginal6810DownstreamInvoke callback,void *opaque,
    uint32_t table,int16_t parameter,int *count) {
    int16_t selected=t64v_scene6810_read_s16(s,0x3e);
    /* Original MIPS reads signed LH, then ADDIU +1
     * in JAL delay slot as signed32, with NO SH16.
     */
    call(callback,opaque,s,T64V_6810_DS_ADVANCE,
         args(WORK_PTR,table,
              (uint32_t)((int32_t)parameter+1),
              (uint32_t)(int32_t)selected));
    (*count)++;
}
int t64v_original_scene6810_downstream(
    T64VOriginalScene6810Entry *s,int original_next,
    uint32_t flags,int32_t stack28,
    T64VOriginal6810DownstreamInvoke cb,void *opaque) {
    int calls=0;
    int16_t mode,parameter;
    if(!s || !cb ||
       (original_next!=T64V_SCENE6810_NEXT_MODE_DISPATCH &&
        original_next!=T64V_SCENE6810_NEXT_COMMON_COMPLETION))
        return -1;
    if(original_next==T64V_SCENE6810_NEXT_COMMON_COMPLETION) {
        finish(s,cb,opaque,&calls);
        return calls;
    }
    /* Original mode is signed LH source0x800DEA4A:
     * not the same as original RAW scene index6/8/10.
     */
    mode=t64v_scene6810_read_s16(s,0x2a);
    switch(mode) {
    case 0:
        if((flags&UINT32_C(0x4000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_NEGATIVE_WAIT,
                 args(SCENE_PTR,1,0,0));
            calls++;
            break;
        }
        call(cb,opaque,s,T64V_6810_DS_INPUT_REFRESH,
             args(SCENE_PTR,0,0,0));
        calls++;
        if((flags&UINT32_C(0x9000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_INPUT_ACTIVE0,
                 args(SCENE_PTR,flags,0,0));
        } else {
            call(cb,opaque,s,T64V_6810_DS_INPUT_IDLE0,
                 args(SCENE_PTR,flags,(uint32_t)stack28,0));
        }
        calls++;
        /* Original 0x8001FE68 SLTI signed32 stack28<2;
         * original SH16 status EA5A =3 or -1.
         */
        t64v_scene6810_write_s16(s,0x3a,
                                 stack28<2 ? 3 : -1);
        if(t64v_scene6810_read_s16(s,0x14)!=10) {
            if(indexed(s,0x2e,&parameter)!=0)return -2;
            advance(s,cb,opaque,UINT32_C(0x80046C88),
                    parameter,&calls);
        } else {
            if(indexed(s,0x2e,&parameter)!=0)return -2;
            advance(s,cb,opaque,UINT32_C(0x80046CC8),
                    parameter,&calls);
        }
        break;
    case 1:
        /* Original 0x1FDD8 LI t0=-1 branch delay slot,
         * 0x1FF18 SH into original EA5A.
         */
        t64v_scene6810_write_s16(s,0x3a,-1);
        if(indexed(s,0x2e,&parameter)!=0)return -2;
        if(parameter!=0) {
            t64v_scene6810_write_s16(s,0x06,1);
            call(cb,opaque,s,T64V_6810_DS_STATE1_NONZERO,
                 args(SCENE_PTR,0,0,0));
            calls++;
            break;
        }
        if((flags&UINT32_C(0x4000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_NEGATIVE_WAIT,
                 args(SCENE_PTR,0,0,0));
            calls++;
            break;
        }
        call(cb,opaque,s,T64V_6810_DS_INPUT_REFRESH,
             args(SCENE_PTR,0,0,0));
        calls++;
        if((flags&UINT32_C(0x9000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_INPUT_ACTIVE1,
                 args(SCENE_PTR,0,0,0));
        } else {
            call(cb,opaque,s,T64V_6810_DS_INPUT_IDLE1,
                 args(SCENE_PTR,flags,0,0));
        }
        calls++;
        /* Source second indexed EA54+2*EA48 is loaded
         * AFTER input handler (which may alter index).
         */
        if(indexed(s,0x34,&parameter)!=0)return -2;
        advance(s,cb,opaque,UINT32_C(0x80046D98),
                parameter,&calls);
        break;
    case 2:
        if((flags&UINT32_C(0x4000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_NEGATIVE_WAIT,
                 args(SCENE_PTR,0,0,0));
        } else if((flags&UINT32_C(0x9000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_INPUT_ACTIVE2,
                 args(SCENE_PTR,0,0,0));
        } else {
            call(cb,opaque,s,T64V_6810_DS_INPUT_IDLE2,
                 args(SCENE_PTR,flags,0,0));
        }
        calls++;
        break;
    case 3:
        if((flags&UINT32_C(0x4000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_NEGATIVE_WAIT,
                 args(SCENE_PTR,0,0,0));
            calls++;
        } else if((flags&UINT32_C(0x9000))!=0U) {
            call(cb,opaque,s,T64V_6810_DS_INPUT_ACTIVE3,
                 args(SCENE_PTR,0,0,0));
            calls++;
            /* Original source0x80020084 reloads global
             * event AFTER callback; 0x80020094 stores
             * original event OR0x800 in branch delay.
             */
            s->global_event|=UINT32_C(0x800);
        } else {
            call(cb,opaque,s,T64V_6810_DS_INPUT_IDLE3,
                 args(SCENE_PTR,flags,0,0));
            calls++;
        }
        call(cb,opaque,s,T64V_6810_DS_FINISH3,
             args(SCENE_PTR,0,0,0));
        calls++;
        break;
    default:
        /* Other original signed mode values immediately
         * fall through to common scene completion.
         */
        break;
    }
    finish(s,cb,opaque,&calls);
    return calls;
}
