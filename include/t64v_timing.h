#ifndef T64V_TIMING_H
#define T64V_TIMING_H
#include <stdint.h>

/* T64V presentation target is independent from the ORIGINAL game tick.
 * Original simulation frequency must be measured before selecting its value.
 */
#define T64V_TARGET_PRESENT_HZ 60U
#define T64V_MAX_SIM_STEPS_PER_PRESENT 4U
#define T64V_MAX_FRAME_DELTA_US 250000U

typedef struct {
    uint64_t previous_us;
    uint64_t debt_units; /* fractional microsecond * sim_hz */
    uint64_t discarded_sim_ticks;
    uint32_t simulation_hz;
} T64VClock;
typedef struct {
    uint32_t simulation_ticks; /* caller executes exact original simulation */
    uint32_t alpha_q16;       /* fractional remainder for presentation only */
    uint32_t discarded_ticks; /* diagnostic hitch indication */
    uint32_t clamped_delta_us;
} T64VFrameStep;

int t64v_clock_init(T64VClock *clock, uint32_t simulation_hz, uint64_t now_us);
T64VFrameStep t64v_clock_advance(T64VClock *clock, uint64_t now_us);
#endif
