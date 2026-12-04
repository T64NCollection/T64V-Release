#ifndef T64V_SESSION_INPUT_M549_H
#define T64V_SESSION_INPUT_M549_H
#include <stdint.h>
#include "../recovered/controller_state.h"

/* Input-only bridge for the recovered session. One original poll per
 * invocation, not one per Vita frame. The caller passes the authoritative
 * current 64-byte BE pad RAM, including any original menu repeat clears.
 * No independent stale copy of controller state is maintained.
 * Counters and output commit only on success. current and next must
 * be disjoint; the caller decides when the original poll occurs. */
typedef struct {
    uint32_t poll_count;
    uint16_t initialized;
} T64VSessionInputClockM549;
int t64v_session_input_m549(T64VSessionInputClockM549 *clock,
    const uint8_t current[64],const T64VRawPad raw[4],uint8_t next[64]);
#endif
