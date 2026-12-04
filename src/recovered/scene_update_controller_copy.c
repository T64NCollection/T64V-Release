#include "scene_update_controller_copy.h"
#include <stdint.h>
int t64v_original_scene_update_controller_copy(T64VOriginalUpdateControllerCopy *s) {
    unsigned i;
    uint32_t selected_or=0U;
    if(!s)return -1;
    /* All four source slots are independently backed by caller-owned
     * player records; original N64 source does not check pointer alias. */
    for(i=0U;i<4U;i++) {
        const uint8_t *in=s->controller_input64+16U*i;
        uint8_t *out=s->player_words_be4[i];
        if(in[0]!=0U || in[1]!=0U) {
            out[0]=in[4];out[1]=in[5];
            out[2]=in[6];out[3]=in[7];
        } else {
            out[0]=0U;out[1]=0U;
            out[2]=0U;out[3]=0U;
        }
        if(s->player_status4[i]!=0U) {
            uint16_t value=(uint16_t)(((uint16_t)out[2]<<8)|out[3]);
            selected_or|=(uint32_t)(int32_t)(int16_t)value;
        }
    }
    s->source_return_v1=selected_or;
    return 0;
}
int t64v_original_scene_update_player_reset(T64VOriginalUpdatePlayerReset *s) {
    unsigned i;
    if(!s)return -1;
    for(i=0U;i<4U;i++) {
        s->original_player_field324_be2[i][0]=0U;
        s->original_player_field324_be2[i][1]=0U;
    }
    return 0;
}
