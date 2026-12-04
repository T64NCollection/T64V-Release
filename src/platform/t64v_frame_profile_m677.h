#ifndef T64V_FRAME_PROFILE_M677_H
#define T64V_FRAME_PROFILE_M677_H
#include <stdint.h>

/* Native presentation timing in microseconds. CPU and texture wait are
 * preparation intervals. Draw and swap divide the output interval. */
enum {
    T64V_PROFILE_UPDATE, T64V_PROFILE_PREPARE, T64V_PROFILE_OUTPUT,
    T64V_PROFILE_CPU_SURFACE, T64V_PROFILE_TEXTURE_WAIT,
    T64V_PROFILE_DRAW, T64V_PROFILE_SWAP, T64V_PROFILE_PHASES
};
typedef struct {
    uint64_t surface_begin,surface_end,wait_begin,wait_end;
} T64VPrepTimingM749;
typedef struct {
    uint64_t start_us,last_us,sum[T64V_PROFILE_PHASES];
    uint32_t samples,peak[T64V_PROFILE_PHASES],average[T64V_PROFILE_PHASES],last_peak[T64V_PROFILE_PHASES];
    uint32_t windows,last_samples,prep_samples,last_prep_samples;
    uint32_t output_samples,last_output_samples;
    unsigned initialized;
} T64VFrameProfileM677;
int t64v_frame_profile_init_m677(T64VFrameProfileM677 *,uint64_t);
int t64v_frame_profile_sample_m677(T64VFrameProfileM677 *,uint64_t,uint64_t,uint64_t,uint64_t);
/* A NULL timing records only the frame's three main phases. Detailed
 * averages use the number of frames for which both intervals were recorded. */
int t64v_frame_profile_sample_m749(T64VFrameProfileM677 *,uint64_t,uint64_t,uint64_t,uint64_t,
    const T64VPrepTimingM749 *);
/* Optional timestamp between ending the drawing scope and swapping buffers.
 * Output detail averages use their own sample count. */
int t64v_frame_profile_sample_m762(T64VFrameProfileM677 *,uint64_t,uint64_t,uint64_t,uint64_t,
    const T64VPrepTimingM749 *,const uint64_t *);
#endif
