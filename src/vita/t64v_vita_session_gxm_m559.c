#include "t64v_vita_session_gxm_m559.h"
#include <vita2d.h>
static void submit(void *context,const T64VGpuPlayRect *r)
{
    (void)context;
    vita2d_draw_rectangle((float)r->x,(float)r->y,(float)r->w,(float)r->h,r->color);
}
int t64v_vita_session_gxm_m559(const T64VVitaSessionTickM555 *tick,
    int first,int rows,int active,T64VSessionRectsM557 *scratch)
{
    return t64v_vita_session_draw_m558(tick,first,rows,active,scratch,submit,0);
}
