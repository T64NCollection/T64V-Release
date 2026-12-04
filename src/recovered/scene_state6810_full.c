#include "scene_state6810_full.h"
typedef struct {
    T64VOriginal6810FullInvoke callback;
    void *opaque;
} Bridge;
static T64VOriginal6810Args args(
    uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3) {
    T64VOriginal6810Args result={a0,a1,a2,a3};
    return result;
}
static void entry_callback(
    void *opaque,int kind,
    T64VOriginalScene6810Entry *s,
    uint32_t a0,uint32_t a1) {
    Bridge *b=(Bridge*)opaque;
    b->callback(b->opaque,T64V_6810_STAGE_ENTRY,
                kind,s,args(a0,a1,0,0));
}
static void downstream_callback(
    void *opaque,int kind,
    T64VOriginalScene6810Entry *s,
    T64VOriginal6810Args a) {
    Bridge *b=(Bridge*)opaque;
    b->callback(b->opaque,T64V_6810_STAGE_DOWNSTREAM,
                kind,s,a);
}
int t64v_original_scene6810_full(
    T64VOriginalScene6810Entry *s,uint32_t flags,
    int32_t stack28,T64VOriginal6810FullInvoke cb,
    void *opaque) {
    Bridge b;
    int next,entry_count,downstream_count;
    uint32_t effective_flags;
    if(!s || !cb)return -1;
    b.callback=cb;b.opaque=opaque;
    entry_count=t64v_original_scene6810_entry(
        s,flags,entry_callback,&b,&next,&effective_flags);
    if(entry_count<0)return entry_count;
    downstream_count=t64v_original_scene6810_downstream(
        s,next,effective_flags,stack28,downstream_callback,&b);
    if(downstream_count<0)return downstream_count;
    return entry_count+downstream_count;
}
