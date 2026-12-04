#include "scene_input_aggregate.h"
#include <stddef.h>
static uint32_t u16(const uint8_t *b,size_t o) {
    return ((uint32_t)b[o]<<8)|(uint32_t)b[o+1U];
}
int t64v_original_scene_input_aggregate(
    const uint8_t original_runtime[60],
    T64VOriginalSceneInputAggregate *output) {
    if(!original_runtime || !output)return -1;
    /* Source MIPS LHU/OR 0x8001F630..0x8001F674.
     * Preserve original exact offset set, which differs
     * from the four offset positions summed below.
     */
    output->flags_or=
        u16(original_runtime,58)|u16(original_runtime,6)|
        u16(original_runtime,10)|u16(original_runtime,22)|
        u16(original_runtime,26)|u16(original_runtime,38)|
        u16(original_runtime,42)|u16(original_runtime,54);
    /* N64 MIPS ADDU 0x8001F68C..0x8001F694,
     * four independent unsigned original halfwords.
     */
    output->counters_sum=
        u16(original_runtime,48)+u16(original_runtime,0)+
        u16(original_runtime,16)+u16(original_runtime,32);
    return 0;
}
