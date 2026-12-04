#include "scene_dispatch_prelude.h"
int t64v_original_scene_dispatch_prelude(T64VOriginalSceneDispatchPrelude *s) {
    T64VOriginalSceneDispatchPrelude n;
    if(!s || s->callback_override>1U)return -1;
    n=*s;
    /* 0x8001F5BC..F5CC: original global event -> history, then zero. */
    n.previous_event_word=n.event_word;
    n.event_word=0U;
    /* 0x8001F5D0 JAL 0x8001CCB0, with 0x8001F5D4 a0 in delay. */
    n.callback_calls++;
    if(n.callback_override!=0U) {
        n.scene_current=n.callback_scene_current;
        n.scene_next=n.callback_scene_next;
        n.supplemental_current=n.callback_supplemental_current;
    }
    /* Critically, source re-reads fields AFTER the external callback. */
    n.scene_previous=n.scene_current;
    n.scene_current=n.scene_next;
    n.supplemental_previous=n.supplemental_current;
    /* Original BEQ tests 5,9,7 in this order; source preserves
     * supplemental fields only for these internal scene indices. */
    if(n.scene_current!=5 && n.scene_current!=9 && n.scene_current!=7) {
        n.supplemental_current=0;
        n.supplemental_previous=0;
    }
    *s=n;
    return 0;
}
