#include "scene_update_handler_entry.h"
#include <stdint.h>
int t64v_original_update_handler_entry(T64VOriginalUpdateHandlerEntry *s) {
    T64VOriginalUpdateHandlerEntry n;
    if(!s || s->source_handler_entry_sp<40U ||
       (s->source_handler_entry_sp&7U)!=0U)return -1;
    n=*s;
    /* Source original0x80020114 LUI a0,0x800e and source
     * JAL0x80020118, original delay ADDIU a0,-5600 (0x800DEA20).
     * Original UPDATE source 0x800150C0 subtracts40 from sp,
     * SW RA from source JAL at sp+28, and SW caller s0 at sp+24.
     * The recovered native M96 prefix/table reuses real N64 source
     * JAL0x80013A90, then writes original scene and dispatch PC. */
    if(t64v_original_scene_update_parent_through_table(&n.parent)!=0)return -1;
    n.source_handler_jal_saved_ra=UINT32_C(0x80020120);
    n.source_handler_saved_old_s0=n.source_handler_old_s0;
    n.source_parent_sp_after_alloc=n.source_handler_entry_sp-UINT32_C(40);
    n.source_parent_live_s0=UINT32_C(0x800DEA20);
    n.source_stop_pc=n.parent.source_selected_pc;
    *s=n;
    return 0;
}
