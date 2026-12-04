#ifndef T64V_VITA_SESSION_TICK_M555_H
#define T64V_VITA_SESSION_TICK_M555_H
#include "../platform/t64v_session_raw_m551.h"
#include "../platform/t64v_session_save_m550.h"
#include "../platform/t64v_session_view_m552.h"
/* Initialized developer session only: one caller-scheduled update.
 * Uses documented local Sony controller port0 with explicit logical
 * slot, then original raw poll at the recovered dispatch boundary.
 * A successful game step is never undone for storage/view failures;
 * those are independent reported outcomes. NULL save_directory
 * disables persistence. No cold boot, FPS scheduling or GPU draw. */
typedef struct {
    T64VSingleTickM546 tick;
    int view_status; /* 0 snapshot valid, -1 non-board scene/unavailable */
    int save_status; /* 0 no pending write, 1 saved, -1 write failed,
                       2 pending but persistence disabled */
    T64VSessionViewM552 view;
} T64VVitaSessionTickM555;
int t64v_vita_session_tick_m555(T64VRom *rom,unsigned slot,
    T64VSessionInputClockM549 *clock,const T64VSingleSessionM546 *session,
    const char *save_directory,T64VVitaSessionTickM555 *out);
int t64v_vita_session_tick_m565(T64VRom *,unsigned,T64VSessionInputClockM549 *,
    const T64VSingleSessionM546 *,const char *,const T64VMainModeGatesM565 *,T64VVitaSessionTickM555 *);
#endif
