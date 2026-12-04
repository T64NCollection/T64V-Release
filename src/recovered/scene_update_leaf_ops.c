#include "scene_update_leaf_ops.h"
#include <stdint.h>
int t64v_original_update_scene579_target(T64VOriginalSceneUpdateLeafState *s) {
    int16_t current;
    unsigned next=0U;
    if(!s)return -1;
    current=(int16_t)(uint16_t)(((uint16_t)s->scene_be64[20]<<8)|s->scene_be64[21]);
    if(current==5)next=6U;
    else if(current==7)next=8U;
    else if(current==9)next=10U;
    if(next!=0U) {
        s->scene_be64[24]=0U;
        s->scene_be64[25]=(uint8_t)next;
    }
    /* Both source default path and scene5/7/9 paths zero source +0x2C.
     * Original unconditional JR delay slot stores source wait1800. */
    s->scene_be64[44]=0U;s->scene_be64[45]=0U;
    s->scene_be64[8]=(uint8_t)(1800U>>8);
    s->scene_be64[9]=(uint8_t)1800U;
    return 0;
}
int t64v_original_update_status315_clear(T64VOriginalSceneUpdateLeafState *s) {
    unsigned i;
    if(!s)return -1;
    for(i=0U;i<4U;i++)s->player_status315[i]=0U;
    return 0;
}
int t64v_original_update_copy32a32b(T64VOriginalSceneUpdateLeafState *s) {
    unsigned i;
    if(!s)return -1;
    for(i=0U;i<4U;i++)s->player_pair32a32b[i][1]=s->player_pair32a32b[i][0];
    return 0;
}
