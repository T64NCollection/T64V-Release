#ifndef T64V_VITA_SESSION_DRAW_M558_H
#define T64V_VITA_SESSION_DRAW_M558_H
#include "t64v_vita_session_tick_m555.h"
#include "../platform/t64v_session_rects_m557.h"
/* Caller owns persistent scratch and active GPU frame. No simulation tick. */
typedef void (*T64VSessionDrawRectM558)(void *,const T64VGpuPlayRect *);
int t64v_vita_session_draw_m558(const T64VVitaSessionTickM555 *tick,
    int first_row,int rows,int active,T64VSessionRectsM557 *scratch,
    T64VSessionDrawRectM558 draw,void *context);
#endif
