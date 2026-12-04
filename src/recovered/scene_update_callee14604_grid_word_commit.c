#include "scene_update_callee14604_grid_word_commit.h"
#include <stdint.h>
int t64v_original_update_callee14604_grid_word_commit(
        T64VOriginalUpdateCallee14604GridWordCommit *s) {
    T64VOriginalUpdateCallee14604GridWordCommit n;
    uint32_t counter;
    if(!s ||
       s->lookup.grid.selected.prefix.source_incoming_ra!=UINT32_C(0x80015588))
        return -1;
    n=*s;
    if(t64v_original_update_callee14604_grid_table(&n.lookup)!=0 ||
       n.lookup.source_stop_pc!=UINT32_C(0x800147BC))return -1;
    counter=n.lookup.grid.source_grid_v1_result;
    if(counter>=32U)return -1;
    /* Original 0x147BC SLL v1*4, 0x147C0 ADDU original table a2,
     * 0x147C4 LW owner-ROM word, original0x147C8 LUI at,
     * original0x147CC SW to global0x800DD554.
     * Source 0x147D0 LW original RA from SP+20; source
     * 0x147D4 SP+=24, original0x147D8 JR/0x147DC NOP. */
    n.source_global_800dd554=n.source_selected_table_words32[counter];
    n.source_return_v0=n.lookup.grid.source_cpu_v0_index_base;
    n.source_return_ra=n.lookup.grid.selected.prefix.source_incoming_ra;
    n.source_return_sp=n.lookup.grid.selected.prefix.source_stack_entry;
    n.source_stop_pc=UINT32_C(0x80015588);
    *s=n;
    return 0;
}
