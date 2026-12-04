#include "t64v_vita_session_draw_m558.h"
#include "../../romloader/t64v_board_buffers_internal.h"
int t64v_vita_session_draw_m558(const T64VVitaSessionTickM555 *tick,
    int first,int rows,int active,T64VSessionRectsM557 *scratch,
    T64VSessionDrawRectM558 draw,void *context)
{
    const T64VBoardBuffer regions[]={{tick,sizeof(*tick)},{scratch,sizeof(*scratch)}};
    if(!draw||!t64v_board_buffers_disjoint(regions,2))return -1;
    if(tick->view_status)return 1;
    if(t64v_session_rects_m557(&tick->view,first,rows,active,scratch))return -1;
    for(size_t i=0;i<scratch->count;i++)draw(context,&scratch->rects[i]);
    return 0;
}
