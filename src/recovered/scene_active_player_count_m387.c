#include "scene_active_player_count_m387.h"

int t64v_original_scene_active_count_fragment_m387(
    uint8_t *scene, size_t scene_bytes)
{
    unsigned mask;
    unsigned count;
    if(scene==NULL || scene_bytes<0x42U)return -1;
    /* Original MIPS loads signed BE16 scene+0x40; ANDIs inspect
     * bits0..3 only; count is always 0..4 including upper sign bit.
     */
    mask=(unsigned)scene[0x41U]&0x0FU;
    count=(mask&1U)+((mask>>1)&1U)+((mask>>2)&1U)+((mask>>3)&1U);
    scene[4]=0U;
    scene[5]=(uint8_t)count;
    return 0;
}
