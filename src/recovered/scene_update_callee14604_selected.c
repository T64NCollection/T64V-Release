#include "scene_update_callee14604_selected.h"
#include <stdint.h>
int t64v_original_update_callee14604_selected(
        T64VOriginalUpdateCallee14604Selected *s) {
    T64VOriginalUpdateCallee14604Selected n;
    int16_t mode;
    unsigned i,j,index;
    uint16_t selector;
    if(!s)return -1;
    mode=(int16_t)(uint16_t)(((uint16_t)s->prefix.source_scene_mode4_be2[0]<<8)|
                            s->prefix.source_scene_mode4_be2[1]);
    selector=(uint16_t)(((uint16_t)s->prefix.source_selector_800dea60_be2[0]<<8)|
                         s->prefix.source_selector_800dea60_be2[1]);
    if(mode>=2)return -1;
    if(selector==1U)index=0U;
    else if(selector==2U)index=1U;
    else if(selector==4U)index=2U;
    else if(selector==8U)index=3U;
    else return -1;
    /* The original Nintendo MIPS code dereferences selected pointer.
     * Native does NOT imitate invalid/misaligned/alias source RAM. */
    for(i=0U;i<4U;i++) {
        uint32_t ptr=s->prefix.source_live_player_pointers4[i];
        if(!ptr || (ptr&3U)!=0U)return -1;
        for(j=0U;j<i;j++)
            if(ptr==s->prefix.source_live_player_pointers4[j])return -1;
    }
    n=*s;
    if(t64v_original_update_callee14604_prefix(&n.prefix)!=0 ||
       n.prefix.source_next_pc!=UINT32_C(0x8001462C) ||
       n.prefix.source_return_v0!=n.prefix.source_live_player_pointers4[index])
        return -1;
    /* Original source 0x8001462C LW a1,24(SP), source
     * 0x80014630 signed LH selected +0x32E, source 0x80014634 J,
     * source 0x80014638 SH +0x24(a1) in J delay slot. */
    n.source_scene24_be2[0]=n.source_player32e_be2[index][0];
    n.source_scene24_be2[1]=n.source_player32e_be2[index][1];
    n.source_stop_pc=UINT32_C(0x800146B8);
    *s=n;
    return 0;
}
