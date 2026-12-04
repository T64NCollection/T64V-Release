#ifndef T64V_SESSION_RECTS_M557_H
#define T64V_SESSION_RECTS_M557_H
#include "t64v_session_view_m552.h"
#include "t64v_gpu_play_rects.h"
/* Developer presentation only. Explicit source row window, no assumed
 * original RDP clipping. At most 640 grid + 100 active + 100 preview
 * cells, three rectangles each. */
#define T64V_SESSION_RECT_CAP 2520
typedef struct {
    size_t count;
    T64VGpuPlayRect rects[T64V_SESSION_RECT_CAP];
} T64VSessionRectsM557;
int t64v_session_rects_m557(const T64VSessionViewM552 *view,
    int first_row,int rows,int show_active,T64VSessionRectsM557 *out);
#endif
