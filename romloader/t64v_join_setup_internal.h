#ifndef T64V_JOIN_SETUP_INTERNAL_H
#define T64V_JOIN_SETUP_INTERNAL_H
#include "../src/recovered/marked_rows.h"

/* Regular, Giga and sensor-free Bio share the join controls. Each category
 * stores its player-count choice and per-slot settings separately. */
static inline int t64v_join_setup_phase(const uint8_t *scene)
{
    const int category = t64v_read_be16(scene + 40);
    return category >= 0 && category <= 2 ? 6 + 2 * category : 0;
}

static inline int t64v_join_choice_selected(const uint8_t *scene)
{
    const int phase = t64v_join_setup_phase(scene);
    return phase && t64v_read_be16(scene + 46 + phase - 6) == 1;
}

static inline int t64v_join_setup_selected(const uint8_t *scene)
{
    return t64v_join_choice_selected(scene) &&
        t64v_read_be16(scene + 20) == t64v_join_setup_phase(scene);
}

static inline unsigned t64v_join_level_offset(const uint8_t *scene)
{
    /* Join settings are stored as consecutive three-byte records. */
    return 53U + 3U * (unsigned)t64v_read_be16(scene + 40);
}
#endif
