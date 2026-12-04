#include "scene_state6810_entry.h"

int16_t t64v_scene6810_read_s16(
    const T64VOriginalScene6810Entry *s,unsigned off) {
    uint16_t u=(uint16_t)(((uint16_t)s->scene_ram[off]<<8)|
                         (uint16_t)s->scene_ram[off+1]);
    return (int16_t)u;
}
void t64v_scene6810_write_s16(
    T64VOriginalScene6810Entry *s,unsigned off,int16_t v) {
    uint16_t u=(uint16_t)v;
    s->scene_ram[off]=(uint8_t)(u>>8);
    s->scene_ram[off+1]=(uint8_t)u;
}
static uint16_t runtime_be16(
    const uint8_t *data,unsigned off) {
    return (uint16_t)(((uint16_t)data[off]<<8)|
                      (uint16_t)data[off+1]);
}
int t64v_original_scene6810_entry(
    T64VOriginalScene6810Entry *s,
    uint32_t original_a3_flags,
    T64VOriginalScene6810EntryInvoke invoke,void *opaque,
    int *source_next,uint32_t *source_flags_out) {
    int16_t count,index,selected,wait;
    unsigned source_index_offset,slot;
    uint32_t flags=original_a3_flags;
    if(!s || !invoke || !source_next || !source_flags_out)
        return -1;

    /* Original source JAL0x800220C0 at0x1FD18;
     * saves a3 in its delay slot to sp+36. The
     * PREPARE callback's a0 is unspecified by
     * the handler; placeholder zero is NOT a
     * statement about original N64 a0.
     */
    invoke(opaque,T64V_SCENE6810_ENTRY_PREPARE,s,0U,0U);
    /* Original JAL0x8001F50C with scene0x800DEA20. */
    invoke(opaque,T64V_SCENE6810_ENTRY_INITIALIZE,
           s,UINT32_C(0x800DEA20),0U);

    /* Original 0x8001FD30 signed LH from 0x800DEA4C,
     * 0x1FD48 SH always to0x800DEA4A (BLEZ delay slot).
     */
    count=t64v_scene6810_read_s16(s,0x2c);
    t64v_scene6810_write_s16(s,0x2a,count);
    if(count>0) {
        /* ORIGINAL 0x8001FD50 LH0x800DEA48; SLL
         * by1 selects signed source halfword from
         * original scene RAM0x800DEA4E+index*2.
         * Native bounds guard prevents arbitrary
         * original N64 unchecked memory reads.
         */
        index=t64v_scene6810_read_s16(s,0x28);
        source_index_offset=(unsigned)((int32_t)0x2e +
                                        (int32_t)index*2);
        if(source_index_offset>126U)return -2;
        if(t64v_scene6810_read_s16(s,source_index_offset)==0) {
            selected=t64v_scene6810_read_s16(s,0x3e);
            slot=(unsigned)(int32_t)selected;
            /* Slot3 reads +54/+58, both inside the supplied 60B. */
            if(slot>3U)return -2;
            /* Original source0x8001FD74..0x1FD84:
             * current 16B original input slot fields
             * unsigned BE16 +6, +10, bitwise OR,
             * OVERWRITING earlier a3 input aggregate.
             */
            flags=(uint32_t)(
                runtime_be16(s->runtime_input,slot*16U+10U)|
                runtime_be16(s->runtime_input,slot*16U+6U));
        }
    }

    /* Original source0x8001FD88 branch delay
     * and0x8001FD98 SH source wait=1800
     * only when effective a3 flags !=0.
     */
    if(flags!=0U)t64v_scene6810_write_s16(s,0x08,1800);
    wait=t64v_scene6810_read_s16(s,0x08);
    *source_flags_out=flags;
    if(wait>=0) {
        /* Original 0x8001FDA8 BGEZ to0x8001FDC0
         * MODE DISPATCH, not included in this slice.
         */
        *source_next=T64V_SCENE6810_NEXT_MODE_DISPATCH;
        return 2;
    }
    /* Original 0x8001FDB0 JAL0x8001DC08
     * a0=original scene state, a1=0 in source
     * delay slot; branch0x1FDB8 then enters
     * original common completion0x800200B0.
     */
    invoke(opaque,T64V_SCENE6810_ENTRY_NEGATIVE_WAIT,
           s,UINT32_C(0x800DEA20),0U);
    *source_next=T64V_SCENE6810_NEXT_COMMON_COMPLETION;
    return 3;
}
