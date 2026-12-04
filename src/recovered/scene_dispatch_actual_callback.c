#include "scene_dispatch_actual_callback.h"
#include <stdint.h>

int t64v_original_scene_callback_clear_bytes(uint32_t *scene_words,
                                            uint32_t capacity_words) {
    uint32_t i,j;
    if(!scene_words || capacity_words<T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS ||
       (((uintptr_t)scene_words)&3U)!=0U)return -1;
    /* Original SB zero at PC 0x8001CCB0..0x8001CCE0:
     * 4 records separated by 64 source bytes; byte fields +0x5E,
     * +0x60 and +0x61. Last SB at 0x8001CCE0 is JR delay slot. */
    for(i=0;i<4U;i++) {
        for(j=0;j<3U;j++) {
            uint32_t offset=UINT32_C(0x5E)+i*64U+
                (j==0U?0U:(j==1U?2U:3U));
            uint32_t shift=(3U-(offset&3U))*8U;
            scene_words[offset>>2]&=~(UINT32_C(0xff)<<shift);
        }
    }
    return 0;
}

int t64v_original_scene_dispatch_actual_callback(T64VOriginalSceneDispatchComposed *s) {
    if(!s || s->state.callback_override!=0U)return -1;
    /* M78 composes all original source before and after the JAL and is
     * itself atomic. M79 clears are disjoint from scene selection and
     * supplemental halfwords, so commuting these 12 writes after the
     * M78 scene state update is identical in final virtual RAM state. */
    if(t64v_original_scene_dispatch_composed(s)!=0)return -1;
    return t64v_original_scene_callback_clear_bytes(
        s->scene_output,T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS);
}
