#ifndef T64V_SCENE_RDP_SURFACE_M655_H
#define T64V_SCENE_RDP_SURFACE_M655_H
#include "scene_rdp_view_m654.h"
typedef struct {uint32_t rectangles,pixels,transparent;} T64VRdpSurfaceReportM655;
/* Bounded 320x240 point-sampled approximation of the source rectangle
 * stream. Recognizes the three recovered board combine modes; rejects
 * unsupported texture/cycle modes. Output stays untouched on failure.
 * Not bit-exact N64 RDP coverage, TMEM, filtering or blending. */
int t64v_rdp_surface_m655(const T64VRdpRectM651 *,size_t,
    int (*)(void *,uint32_t,void *,size_t),void *,
    uint32_t *,size_t,T64VRdpSurfaceReportM655 *);
/* M664: eight-entry per-surface source view cache. Reader bytes must be
 * immutable for the entire call. Cache never persists across frames.
 * Statistics and pixels are atomic on failure. */
typedef struct {uint32_t hits,misses;} T64VRdpCacheReportM664;
int t64v_rdp_surface_cached_m664(const T64VRdpRectM651 *,size_t,
    int (*)(void *,uint32_t,void *,size_t),void *,uint32_t *,size_t,
    T64VRdpSurfaceReportM655 *,T64VRdpCacheReportM664 *);
/* In-place disposable surface; failed scratch must not be presented.
 * Report and stats are unchanged on failure. */
int t64v_rdp_surface_scratch_m666(const T64VRdpRectM651 *,size_t,
    int (*)(void *,uint32_t,void *,size_t),void *,uint32_t *,size_t,
    T64VRdpSurfaceReportM655 *,T64VRdpCacheReportM664 *);
/* Reuse eight view slots, but invalidate all entries at every frame.
 * Caller owns disposable memory; no stale views survive a call. */
#define T64V_VIEW_CACHE_CAP_M669 8U
#define T64V_SMALL_RGBA_PIXELS_M760 64U
typedef struct {
    T64VRdpRectM651 key;
    T64VRdpViewM654 view;
    unsigned valid, opaque_state;
    uint32_t opaque_rgba[T64V_SMALL_RGBA_PIXELS_M760];
} T64VRdpViewEntryM669;
typedef struct {
    T64VRdpViewEntryM669 entries[T64V_VIEW_CACHE_CAP_M669];
    unsigned next;
    T64VRdpCacheReportM664 report;
} T64VRdpViewCacheM669;
int t64v_rdp_surface_workspace_m669(const T64VRdpRectM651 *,size_t,
    int (*)(void *,uint32_t,void *,size_t),void *,uint32_t *,size_t,
    T64VRdpSurfaceReportM655 *,T64VRdpCacheReportM664 *,T64VRdpViewCacheM669 *);
#ifdef T64V_RASTER_WORK_M908
enum {
    T64V_RASTER_SOLID_ZERO_M908,T64V_RASTER_SOLID_OPAQUE_M908,
    T64V_RASTER_SOLID_BLEND_M908,T64V_RASTER_LINEAR_OPAQUE_M908,
    T64V_RASTER_LINEAR_MASKED_M908,T64V_RASTER_MAPPED_RGBA_M908,
    T64V_RASTER_MAPPED_CI_M908,T64V_RASTER_SHADE_RGBA_M908,
    T64V_RASTER_SHADE_CI_M908,T64V_RASTER_PATHS_M908
};
/* Counts only; no per-pixel instrumentation. Area is clipped sample area,
 * including transparent samples and repeated writes, not unique screen
 * coverage. Read calls include unsuccessful TLUT prefix probes. Bytes
 * requested/accepted are logical reader traffic, not physical ROM I/O.
 * All counters describe one complete successful disposable surface. */
typedef struct {
    uint64_t rectangles[T64V_RASTER_PATHS_M908],area[T64V_RASTER_PATHS_M908];
    uint64_t clipped,axis_samples,view_probes,view_hits,view_misses;
    uint64_t rgba_loads,ci_loads,texture_bytes,palette_bytes;
    uint64_t reads,refused_reads,requested_bytes,accepted_bytes;
    /* Partition translucent solid area by shade; alpha bounds zero
     * if no translucent solid was sampled. */
    uint64_t blend_black_area,blend_gray_area,blend_color_area;
    uint64_t blend_alpha_min,blend_alpha_max;
    uint64_t blend_quarter_black_area; /* subset of black area, alpha 191 */
} T64VRasterWorkM908;
int t64v_rdp_surface_profiled_m908(const T64VRdpRectM651 *,size_t,
    int (*)(void *,uint32_t,void *,size_t),void *,uint32_t *,size_t,
    T64VRdpSurfaceReportM655 *,T64VRdpCacheReportM664 *,T64VRdpViewCacheM669 *,
    T64VRasterWorkM908 *);
#endif
#endif
