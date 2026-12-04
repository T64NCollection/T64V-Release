#ifndef T64V_VITA_SESSION_FRAME_M560_H
#define T64V_VITA_SESSION_FRAME_M560_H
#include "t64v_vita_session_gxm_m559.h"
#include "../../include/t64v_timing.h"
/* Persistent caller-owned driver; explicit developer simulation frequency.
 * Frame output is separate from live session memory. Reinitialize only
 * after the caller resolves a terminal update error or scene boundary. */
#define T64V_FRAME_MAIN_MODE_BOUNDARY_M560 1
typedef struct {
    T64VClock clock;
    T64VVitaSessionTickM555 latest;
    uint64_t completed_updates,presents;
    int terminal_status;
    unsigned has_snapshot;
} T64VVitaSessionFrameM560;
typedef struct {
    T64VFrameStep schedule;
    unsigned completed;
    int update_status,draw_status;
} T64VVitaSessionFrameReportM560;
int t64v_vita_session_frame_init_m560(T64VVitaSessionFrameM560 *driver,
    unsigned hz,uint64_t now_us);
/* Caller initializes vita2d, sets clear color and vblank policy. This
 * owns one begin/clear/end/swap. No stale draw after failure.
 * Returns 0 for a present, 1 for a terminal update error or an actual
 * main-mode boundary (report.update_status), -1 for invalid arguments. */
int t64v_vita_session_frame_m560(T64VVitaSessionFrameM560 *driver,
    uint64_t now_us,T64VRom *rom,unsigned slot,T64VSessionInputClockM549 *input,
    const T64VSingleSessionM546 *session,const char *save_directory,
    int first_row,int rows,int show_active,T64VSessionRectsM557 *scratch,
    T64VVitaSessionFrameReportM560 *report);
/* Non-NULL gates allow phase4 to run, sampled from caller-owned resource
 * state for this present. No implicit readiness; no change to legacy ABI. */
int t64v_vita_session_frame_m565(T64VVitaSessionFrameM560 *,uint64_t,
    T64VRom *,unsigned,T64VSessionInputClockM549 *,const T64VSingleSessionM546 *,
    const char *,const T64VMainModeGatesM565 *,int,int,int,T64VSessionRectsM557 *,T64VVitaSessionFrameReportM560 *);
/* Optional non-board presentation provider. prepare runs before GXM
 * begin, draw inside the frame after clear. 0 ready, 1 unavailable, -1
 * error. No callback on a terminal simulation failure. Caller owns
 * context and all nested memory; it must be disjoint from session state. */
typedef struct {
    void *context;
    size_t context_bytes;
    int (*prepare)(void *,const T64VMultiFrameM505 *);
    int (*draw)(void *);
} T64VSessionPresenterM568;
int t64v_vita_session_frame_m568(T64VVitaSessionFrameM560 *,uint64_t,
    T64VRom *,unsigned,T64VSessionInputClockM549 *,const T64VSingleSessionM546 *,
    const char *,const T64VMainModeGatesM565 *,const T64VSessionPresenterM568 *,
    int,int,int,T64VSessionRectsM557 *,T64VVitaSessionFrameReportM560 *);
#endif
