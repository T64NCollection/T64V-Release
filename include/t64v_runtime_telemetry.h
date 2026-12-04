#ifndef T64V_RUNTIME_TELEMETRY_H
#define T64V_RUNTIME_TELEMETRY_H
#include <stdint.h>
/* Portable instrumentation of T64V's DEVELOPMENT presentation and
 * game loop. These rates describe Vita wrapper execution only, NOT
 * original Nintendo N64 game-worker/VI scheduler timing. */
typedef struct {
    uint64_t window_start_us;
    uint64_t window_present_frames;
    uint64_t window_due_ticks;
    uint64_t window_attempted_ticks;
    uint64_t window_completed_ticks;
    uint64_t window_discarded_ticks;
    uint64_t window_catchup_frames;
    uint64_t total_completed_ticks;
    uint64_t total_discarded_ticks;
    uint32_t present_fps;
    uint32_t scheduled_ticks_per_sec;
    uint32_t attempted_ticks_per_sec;
    uint32_t completed_ticks_per_sec;
    uint32_t discarded_ticks_per_sec;
    uint32_t catchup_frames_per_window;
    uint32_t completed_windows;
} T64VRuntimeTelemetry;
int t64v_telemetry_init(T64VRuntimeTelemetry *m, uint64_t start_us);
/* Called exactly once AFTER a completed display presentation.
 * scheduled: fixed-clock developer ticks due this display frame;
 * attempted: actual calls to the experimental gameplay loop;
 * completed: those returned success; discarded: clock hitch cap.
 * Returns 1 when a new ~1-second sample is published; 0 otherwise,
 * -1 for invalid counters, NULL or backwards time (no mutation). */
int t64v_telemetry_present(T64VRuntimeTelemetry *m, uint64_t now_us,
                           uint32_t scheduled, uint32_t attempted,
                           uint32_t completed, uint32_t discarded);
#endif
