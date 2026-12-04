#include "scene_dispatch_jump_table.h"
#include <stdint.h>
int t64v_original_scene_dispatch_jump_table(T64VOriginalSceneJumpTable *s) {
    uint32_t target;
    if(!s)return -1;
    if(s->current_scene>=T64V_ORIGINAL_SCENE_TABLE_ENTRIES) {
        s->dispatch_token=0;
        s->selected_pc=UINT32_C(0x800202D8);
        return 0;
    }
    target=s->source_targets[s->current_scene];
    if((target&3U)!=0U || target<UINT32_C(0x8001F72C) ||
       target>UINT32_C(0x800202D8))return -1;
    s->dispatch_token=0;
    s->selected_pc=target;
    return 0;
}
