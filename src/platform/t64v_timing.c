#include "../../include/t64v_timing.h"
#include <stddef.h>
#include <string.h>
#define ONE_SECOND_US UINT64_C(1000000)

/* This is a platform-agnostic clock, NOT game timing recovered from the ROM.
 * Rendering never modifies gravity, input events, lock delays or sound ticks.
 */
int t64v_clock_init(T64VClock *clock, uint32_t simulation_hz, uint64_t now_us) {
    if(clock==NULL || simulation_hz==0 || simulation_hz>240U) return -1;
    memset(clock,0,sizeof(*clock));
    clock->simulation_hz=simulation_hz;
    clock->previous_us=now_us;
    return 0;
}
T64VFrameStep t64v_clock_advance(T64VClock *clock, uint64_t now_us) {
    T64VFrameStep out={0,0,0,0};
    uint64_t delta,units,due;
    if(clock==NULL || clock->simulation_hz==0) return out;
    delta=(now_us>=clock->previous_us)?now_us-clock->previous_us:0;
    clock->previous_us=now_us;
    if(delta>T64V_MAX_FRAME_DELTA_US) delta=T64V_MAX_FRAME_DELTA_US;
    out.clamped_delta_us=(uint32_t)delta;
    units=clock->debt_units+delta*clock->simulation_hz;
    due=units/ONE_SECOND_US;
    clock->debt_units=units%ONE_SECOND_US;
    if(due>T64V_MAX_SIM_STEPS_PER_PRESENT) {
        out.discarded_ticks=(uint32_t)(due-T64V_MAX_SIM_STEPS_PER_PRESENT);
        clock->discarded_sim_ticks+=out.discarded_ticks;
        due=T64V_MAX_SIM_STEPS_PER_PRESENT;
    }
    out.simulation_ticks=(uint32_t)due;
    out.alpha_q16=(uint32_t)((clock->debt_units*65536U)/ONE_SECOND_US);
    return out;
}
