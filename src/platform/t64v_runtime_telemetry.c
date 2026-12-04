#include "../../include/t64v_runtime_telemetry.h"
#include <limits.h>
#include <stddef.h>
#include <string.h>
#define SECOND_US UINT64_C(1000000)
static uint32_t rate(uint64_t items,uint64_t elapsed_us) {
    uint64_t rounded;
    /* All rate windows reset at >=1s; avoid multiplying by a million
     * before dividing if an unusually long startup/pause occurred. */
    uint64_t quotient=items/elapsed_us;
    uint64_t rem=items%elapsed_us;
    if(quotient>UINT32_MAX/SECOND_US)return UINT32_MAX;
    rounded=quotient*SECOND_US+(rem*SECOND_US+elapsed_us/2U)/elapsed_us;
    return (uint32_t)(rounded>UINT32_MAX?UINT32_MAX:rounded);
}
static uint32_t clamp_u32(uint64_t v) {
    return (uint32_t)(v>UINT32_MAX?UINT32_MAX:v);
}
int t64v_telemetry_init(T64VRuntimeTelemetry *m,uint64_t start_us) {
    if(m==NULL)return -1;
    memset(m,0,sizeof(*m));
    m->window_start_us=start_us;
    return 0;
}
int t64v_telemetry_present(T64VRuntimeTelemetry *m,uint64_t now_us,
                           uint32_t scheduled,uint32_t attempted,
                           uint32_t completed,uint32_t discarded) {
    uint64_t elapsed;
    if(m==NULL || now_us<m->window_start_us ||
       attempted>scheduled || completed>attempted)return -1;
    m->window_present_frames++;
    m->window_due_ticks+=scheduled;
    m->window_attempted_ticks+=attempted;
    m->window_completed_ticks+=completed;
    m->window_discarded_ticks+=discarded;
    m->window_catchup_frames+=(scheduled>1U);
    m->total_completed_ticks+=completed;
    m->total_discarded_ticks+=discarded;
    elapsed=now_us-m->window_start_us;
    if(elapsed<SECOND_US)return 0;
    m->present_fps=rate(m->window_present_frames,elapsed);
    m->scheduled_ticks_per_sec=rate(m->window_due_ticks,elapsed);
    m->attempted_ticks_per_sec=rate(m->window_attempted_ticks,elapsed);
    m->completed_ticks_per_sec=rate(m->window_completed_ticks,elapsed);
    m->discarded_ticks_per_sec=rate(m->window_discarded_ticks,elapsed);
    m->catchup_frames_per_window=clamp_u32(m->window_catchup_frames);
    if(m->completed_windows<UINT32_MAX)m->completed_windows++;
    m->window_start_us=now_us;
    m->window_present_frames=0;
    m->window_due_ticks=0;
    m->window_attempted_ticks=0;
    m->window_completed_ticks=0;
    m->window_discarded_ticks=0;
    m->window_catchup_frames=0;
    return 1;
}
