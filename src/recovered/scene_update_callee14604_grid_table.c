#include "scene_update_callee14604_grid_table.h"
#include <stdint.h>
static int16_t n64_signed(const uint8_t be[2]) {
    return (int16_t)(uint16_t)(((uint16_t)be[0]<<8)|be[1]);
}
int t64v_original_update_callee14604_grid_table(
        T64VOriginalUpdateCallee14604GridTable *s) {
    T64VOriginalUpdateCallee14604GridTable n;
    int32_t row,index;
    uint32_t selected;
    if(!s)return -1;
    row=n64_signed(s->grid.source_scene28_be2);
    index=(int32_t)n64_signed(s->grid.source_scene6_be2)-1;
    /* The owner ROM at 0x80041D10 has 12 genuine aligned original
     * table pointer words. The next 4 source words are not valid
     * virtual pointer words: do NOT invent a source fourth row. */
    if(row<0 || row>=3)return -1;
    selected=s->source_owner_table_ptrs12[4U*(uint32_t)row+
                                          ((uint32_t)index&3U)];
    if((selected&3U)!=0U || selected<UINT32_C(0x80000000) ||
       selected>=UINT32_C(0x81000000))return -1;
    n=*s;
    if(t64v_original_update_callee14604_unequal_grid(&n.grid)!=0 ||
       n.grid.source_stop_pc!=UINT32_C(0x80014714))return -1;
    /* Actual original 0x14714 LH scene+0x06, LH scene+0x28,
     * original t8=(source index-1)&3, offset=(row<<4)+(t8<<2).
     * Source original 0x14738 J 0x147BC executes original
     * 0x1473C LW a2,7440(a2) in delay: base0x80041D10. */
    n.source_selected_a2=selected;
    n.source_stop_pc=UINT32_C(0x800147BC);
    *s=n;
    return 0;
}
