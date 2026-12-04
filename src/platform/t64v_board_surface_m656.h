#ifndef T64V_BOARD_SURFACE_M656_H
#define T64V_BOARD_SURFACE_M656_H
#include "t64v_board_stream_m649.h"
#include "../recovered/scene_flatten_dl_m650.h"
#include "../recovered/scene_rdp_surface_m655.h"
typedef struct {
    T64VBoardStreamM649 stream;
    T64VFlatReportM650 flat;
    T64VRdpReportM651 packets;
    T64VRdpSurfaceReportM655 draw;
} T64VBoardSurfaceReportM656;
/* Developer point-sampled original board composition, over the current
 * original background image. Scratch is explicit; destination/report
 * remain unchanged on error. No changes to the live session. */
int t64v_board_surface_m656(T64VRom *,const T64VColdGraphicsM623 *,const T64VBoardAssetsM649 *,
    const uint8_t [32],uint32_t *,uint32_t *,size_t,T64VBoardSurfaceReportM656 *);
/* Complete gameplay foreground through original scene renderer return. */
int t64v_game_surface_m662(T64VRom *,const T64VColdGraphicsM623 *,const T64VBoardAssetsM649 *,
    const uint8_t [32],uint32_t *,uint32_t *,size_t,T64VBoardSurfaceReportM656 *);
/* Persistent rendering workspace. Owned by one caller, not shareable
 * across concurrent frames. Creation allocates bounded command buffers;
 * rectangle storage grows only as needed. Destroy accepts NULL. */
typedef struct T64VGameWorkspaceM667 T64VGameWorkspaceM667;
T64VGameWorkspaceM667 *t64v_game_workspace_create_m667(void);
void t64v_game_workspace_destroy_m667(T64VGameWorkspaceM667 *);
typedef struct {uint32_t bytes,packet_capacity,growths,frames;} T64VGameWorkspaceReportM667;
int t64v_game_workspace_report_m667(const T64VGameWorkspaceM667 *,T64VGameWorkspaceReportM667 *);
#ifdef T64V_RASTER_WORK_M908
/* Last successful complete workspace surface only. */
int t64v_game_workspace_raster_work_m908(const T64VGameWorkspaceM667 *,T64VRasterWorkM908 *);
#endif
#ifdef T64V_BACKDROP_REUSE_M905
/* Counts background operations, including later foreground failures. */
int t64v_game_workspace_backdrop_m905(const T64VGameWorkspaceM667 *,uint64_t stats[3]);
#endif
int t64v_game_surface_workspace_m667(T64VRom *,const T64VColdGraphicsM623 *,const T64VBoardAssetsM649 *,
    const uint8_t [32],uint32_t *,uint32_t *,size_t,T64VBoardSurfaceReportM656 *,T64VGameWorkspaceM667 *);
/* Compose into a private buffer that the caller publishes only on success.
 * On failure the pixel buffer may change; the report stays transactional. */
int t64v_game_surface_staged_m864(T64VRom *, const T64VColdGraphicsM623 *,
    const T64VBoardAssetsM649 *, const uint8_t [32], uint32_t *, size_t,
    T64VBoardSurfaceReportM656 *, T64VGameWorkspaceM667 *);
#ifdef T64V_SURFACE_PHASE_M906
enum {
    T64V_SURFACE_SETUP_M906=0,T64V_SURFACE_BACKDROP_M906,
    T64V_SURFACE_EMIT_M906,T64V_SURFACE_FLATTEN_M906,
    T64V_SURFACE_PACKETS_M906,T64V_SURFACE_RASTER_M906,
    T64V_SURFACE_PUBLISH_M906,T64V_SURFACE_PHASES_M906
};
typedef uint64_t (*T64VSurfaceClockM906)(void);
typedef struct {
    uint64_t phase[T64V_SURFACE_PHASES_M906],total;
    unsigned valid;
} T64VSurfaceTimingM906;
/* Opt-in measurement only of the actual staged renderer. Clock is
 * caller-supplied, monotonic, non-reentrant and cannot mutate render
 * inputs. Units are the caller's clock units (host ns, Vita us).
 * Measure after the initial API/disjoint guards through successful
 * report publication. Invalid clock order yields valid=0 but does not
 * turn successful rendering into a failure. On render failure timing
 * and report remain unchanged, staged pixels are disposable as M864.
 * No clock calls on rejected API arguments. */
int t64v_game_surface_profiled_m906(T64VRom *,const T64VColdGraphicsM623 *,
    const T64VBoardAssetsM649 *,const uint8_t [32],uint32_t *,size_t,
    T64VBoardSurfaceReportM656 *,T64VGameWorkspaceM667 *,
    T64VSurfaceClockM906,T64VSurfaceTimingM906 *);
#endif
#endif
