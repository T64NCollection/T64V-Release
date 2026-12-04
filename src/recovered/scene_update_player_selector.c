#include "scene_update_player_selector.h"
#include <stdint.h>
int t64v_original_update_player_selector(T64VOriginalUpdatePlayerSelector *s) {
    int16_t selected;
    unsigned index;
    if(!s)return -1;
    selected=(int16_t)(uint16_t)(((uint16_t)s->source_selector_be2[0]<<8)|
                               s->source_selector_be2[1]);
    switch(selected) {
        case 1:index=0U;break;
        case 2:index=1U;break;
        case 4:index=2U;break;
        case 8:index=3U;break;
        default:s->source_return_v0=0U;return 0;
    }
    /* Original four selected N64 JR return delay slots each issue
     * the actual LW of that source player's live pointer word. */
    s->source_return_v0=s->source_player_pointer_words4[index];
    return 0;
}
