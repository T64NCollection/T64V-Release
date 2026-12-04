#include "scene_states1217.h"

#define ORIGINAL_SCENE_PTR UINT32_C(0x800DEA20)

static T64VOriginalScene1217Args args(uint32_t a0) {
    T64VOriginalScene1217Args a={a0,0,0,0};
    return a;
}
int16_t t64v_scene1217_get_s16(
    const T64VOriginalScene1217 *s,unsigned off) {
    uint16_t v=(uint16_t)(((uint16_t)s->scene_ram[off]<<8)|
                          (uint16_t)s->scene_ram[off+1]);
    return (int16_t)v;
}
void t64v_scene1217_put_s16(
    T64VOriginalScene1217 *s,unsigned off,int16_t value) {
    uint16_t v=(uint16_t)value;
    s->scene_ram[off]=(uint8_t)(v>>8);
    s->scene_ram[off+1]=(uint8_t)v;
}
static void invoke(
    T64VOriginalScene1217Invoke cb,void *opaque,
    T64VOriginalScene1217 *s,int call) {
    cb(opaque,call,s,args(
       call==T64V_SCENE1217_TRANSITION
         ? UINT32_C(15) : ORIGINAL_SCENE_PTR));
}
int t64v_original_scene1217(
    T64VOriginalScene1217 *s,uint32_t flags,
    T64VOriginalScene1217Invoke cb,void *opaque) {
    int calls=0;
    int16_t current,desired,wait;
    if(!s || !cb)return -1;

    /* Original 0x80020160/0x80020164:
     * source signed desired/current read ONCE,
     * before any optional external callbacks.
     * Original source 0x80020170 BNE jumps directly
     * to output-pending/transition gate when different.
     */
    desired=t64v_scene1217_get_s16(s,0x18);
    current=t64v_scene1217_get_s16(s,0x14);
    if(current!=desired)goto transition_gate;

    /* Original N64 source0x80020178 LW busy=0x80042EE8:
     * when busy, source increments signed wait SH16
     * (including signed wrap), then exits WITHOUT
     * executing the original input callback.
     */
    if(s->auxiliary_busy!=0U) {
        wait=t64v_scene1217_get_s16(s,0x08);
        t64v_scene1217_put_s16(s,0x08,
            (int16_t)(uint16_t)((int32_t)wait+1));
        return calls;
    }
    /* Original t3 = original input a3 &0xD000:
     * only this mask decides the first callback.
     * Original 0x8002019C SW0 phase occurs
     * AFTER that callback; it may overwrite
     * a phase change performed by the callback.
     */
    if((flags&UINT32_C(0xD000))!=0U) {
        invoke(cb,opaque,s,T64V_SCENE1217_INPUT_OR_ADVANCE);
        ++calls;
        s->scene17_phase=0U;
    }
    /* Original 0x800201A4 LH signed WAIT AFTER
     * the optional input callback, then BGEZ.
     * Note: original switch raw state is RELOADED
     * again only after WAIT passes as negative.
     */
    wait=t64v_scene1217_get_s16(s,0x08);
    if(wait>=0)return calls;

    /* Original 0x800201B8 reloads signed CURRENT
     * AFTER any input callback. Unsigned test
     * (current-12) <6 controls original inner
     * second ROM jump table0x8004B1BC.
     * No implicit fallthrough between six
     * source cases.
     */
    current=t64v_scene1217_get_s16(s,0x14);
    switch(current) {
    case 12:
        invoke(cb,opaque,s,T64V_SCENE1217_STATE12);
        ++calls;
        break;
    case 13:
        invoke(cb,opaque,s,T64V_SCENE1217_STATE13);
        ++calls;
        break;
    case 14:
        invoke(cb,opaque,s,T64V_SCENE1217_STATE14);
        ++calls;
        break;
    case 15:
        invoke(cb,opaque,s,T64V_SCENE1217_STATE15);
        ++calls;
        break;
    case 16:
        invoke(cb,opaque,s,T64V_SCENE1217_STATE16);
        ++calls;
        break;
    case 17: {
        /* Original 0x80020244 loads unsigned 32bit
         * original global phase0x800469CC.
         * If exactly2, source SW0 phase in original
         * unconditional branch DELAY slot, then
         * original complete callback0x8001D08C.
         * Otherwise compute (phase&1)+1 and store
         * BEFORE EXTERNAL0x8001D0D4 input callback,
         * then exit without another phase reset.
         */
        uint32_t phase=s->scene17_phase;
        if(phase==2U) {
            s->scene17_phase=0U;
            invoke(cb,opaque,s,T64V_SCENE1217_STATE17_COMPLETE);
        } else {
            s->scene17_phase=(phase&1U)+1U;
            invoke(cb,opaque,s,T64V_SCENE1217_INPUT_OR_ADVANCE);
        }
        ++calls;
        break;
    }
    default:
        /* Unsupported current raw index can occur
         * because original external callback mutates
         * scene CURRENT after the initial equal check.
         * Original SLTIU rejects it without callbacks.
         */
        break;
    }
    return calls;

transition_gate:
    /* Original 0x800202AC reads output_pending
     * global0x800DD550. Source does not reload
     * desired scene here: original v1 retained
     * from initial 0x80020160 signed LH.
     * If a pending output is present, skip transition.
     */
    if(s->output_pending!=0U)return calls;
    /* Original0x800202BC re-reads signed CURRENT,
     * not saved initial current. No callback occurs
     * on this path, but read is preserved explicitly.
     */
    current=t64v_scene1217_get_s16(s,0x14);
    t64v_scene1217_put_s16(s,0x1a,current);
    /* Original JAL0x8000E554 delay slot SH16 desired
     * EA36 BEFORE external transition callback.
     */
    t64v_scene1217_put_s16(s,0x16,desired);
    invoke(cb,opaque,s,T64V_SCENE1217_TRANSITION);
    ++calls;
    return calls;
}
