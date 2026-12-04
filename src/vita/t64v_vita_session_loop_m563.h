#ifndef T64V_VITA_SESSION_LOOP_M563_H
#define T64V_VITA_SESSION_LOOP_M563_H
#include "t64v_vita_session_frame_m560.h"
#include "../../include/t64v_runtime_telemetry.h"
/* Native clock + diagnostics for an initialized developer session.
 * FPS is measured after actual swap return, not assumed from target Hz. */
typedef struct {
    T64VVitaSessionFrameM560 frame;
    T64VRuntimeTelemetry telemetry;
} T64VVitaSessionLoopM563;
typedef struct {
    T64VVitaSessionFrameReportM560 frame;
    int telemetry_status; /* 1 new sample, 0 none, -1 clock/counter error */
    uint64_t before_us,after_us;
} T64VVitaSessionLoopReportM563;
int t64v_vita_session_loop_init_m563(T64VVitaSessionLoopM563 *loop,unsigned hz);
int t64v_vita_session_loop_m563(T64VVitaSessionLoopM563 *loop,
    T64VRom *rom,unsigned slot,T64VSessionInputClockM549 *input,
    const T64VSingleSessionM546 *session,const char *save_directory,
    int first_row,int rows,int show_active,T64VSessionRectsM557 *scratch,
    T64VVitaSessionLoopReportM563 *out);
int t64v_vita_session_loop_m565(T64VVitaSessionLoopM563 *,T64VRom *,
    unsigned,T64VSessionInputClockM549 *,const T64VSingleSessionM546 *,const char *,
    const T64VMainModeGatesM565 *,int,int,int,T64VSessionRectsM557 *,T64VVitaSessionLoopReportM563 *);
int t64v_vita_session_loop_m568(T64VVitaSessionLoopM563 *,T64VRom *,
    unsigned,T64VSessionInputClockM549 *,const T64VSingleSessionM546 *,const char *,
    const T64VMainModeGatesM565 *,const T64VSessionPresenterM568 *,int,int,int,
    T64VSessionRectsM557 *,T64VVitaSessionLoopReportM563 *);
#endif
