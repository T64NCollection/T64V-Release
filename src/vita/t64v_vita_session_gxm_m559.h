#ifndef T64V_VITA_SESSION_GXM_M559_H
#define T64V_VITA_SESSION_GXM_M559_H
#include "t64v_vita_session_draw_m558.h"
/* Submit the developer board into an already-open vita2d drawing frame.
 * Caller owns frame begin/end/swap and scratch; no simulation or scheduling. */
int t64v_vita_session_gxm_m559(const T64VVitaSessionTickM555 *tick,
    int first_row,int rows,int active,T64VSessionRectsM557 *scratch);
#endif
