#ifndef T64V_SCENE_INPUT_AGGREGATE_H
#define T64V_SCENE_INPUT_AGGREGATE_H
#include <stdint.h>
/*
 * Original N64 ROM scene input aggregation 0x8001F630..0x8001F694.
 * Reads 12 unsigned big-endian halfwords from original
 * source runtime RAM at 0x8004E428 (not Nintendo ROM).
 * ORs 8 input fields into original a3 flags; separately
 * sums four other LHU fields into original t1 as uint32.
 *
 * Data parameter is caller-supplied LIVE runtime RAM,
 * not a ROM table, game asset, or controller state emulator.
 */
typedef struct {
    uint32_t flags_or;
    uint32_t counters_sum;
} T64VOriginalSceneInputAggregate;

int t64v_original_scene_input_aggregate(
    const uint8_t original_runtime[60],
    T64VOriginalSceneInputAggregate *output);
/* 8001CAD4 scans every port's pressed/repeated bits in order.
 * The original returns zero when none match (index 4 masked with 3). */
static inline int32_t t64v_original_first_matching_controller(const uint8_t slots[64], uint32_t mask)
{
    for (int32_t port = 0; port < 4; ++port) {
        const uint8_t *pad = slots + 16 * port;
        uint32_t pressed = ((uint32_t)pad[6] << 8) | pad[7];
        uint32_t repeated = ((uint32_t)pad[10] << 8) | pad[11];
        if ((pressed | repeated) & mask) return port;
    }
    return 0;
}

#endif
