#include "t64v_session_rects_m557.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#define RGB(r,g,b) (0xff000000U|((uint32_t)(b)<<16)|((uint32_t)(g)<<8)|(r))
static uint32_t color(unsigned n)
{
    static const uint32_t p[]={RGB(117,140,158),RGB(150,120,180),
        RGB(82,156,153),RGB(188,152,96),RGB(135,170,90),
        RGB(184,103,103),RGB(110,132,195),RGB(165,155,135)};
    return p[n%8];
}
static void add(T64VSessionRectsM557 *o,int x,int y,int w,int h,uint32_t c)
{
    o->rects[o->count++]=(T64VGpuPlayRect){x,y,w,h,c};
}
static void cell(T64VSessionRectsM557 *o,int x,int y,int s,unsigned n)
{
    add(o,x+1,y+1,s-2,s-2,color(n));
    add(o,x+2,y+2,s-4,2,RGB(202,206,209));
    add(o,x+2,y+s-4,s-4,2,RGB(34,38,42));
}
int t64v_session_rects_m557(const T64VSessionViewM552 *v,
    int first,int rows,int active,T64VSessionRectsM557 *o)
{
    const T64VBoardBuffer regions[]={{v,sizeof(*v)},{o,sizeof(*o)}};
    if(!t64v_board_buffers_disjoint(regions,2)||v->width<1||v->width>20||
       v->height<1||v->height>32||first<0||first>=v->height||
       rows<1||rows>v->height-first||(active!=0&&active!=1))return -1;
    int s=420/rows;if(s>21)s=21;if(s>420/v->width)s=420/v->width;
    int left=403-v->width*s/2,top=70;
    o->count=0;
    for(int y=0;y<rows;y++)for(int x=0;x<v->width;x++){
        unsigned tag=v->grid[(first+y)*20+x];
        if(tag)cell(o,left+x*s,top+y*s,s,tag&15);
        else {
            add(o,left+x*s,top+y*s,s,1,RGB(21,26,33));
            add(o,left+x*s,top+y*s,1,s,RGB(21,26,33));
        }
    }
    for(int which=0;which<2;which++){
        if(!which&&!active)continue;
        const T64VSessionPieceM552 *p=which?&v->preview:&v->active;
        int scale=p->size_flag?2:1;
        for(int y=0;y<5;y++)for(int x=0;x<5;x++)if(p->shape[y*5+x])
            for(int dy=0;dy<scale;dy++)for(int dx=0;dx<scale;dx++){
                int col=x*scale+dx,row=y*scale+dy;
                if(which)cell(o,650+col*s,90+row*s,s,(unsigned)(uint16_t)p->extra+1);
                else {
                    col+=p->x;row+=p->y-first;
                    if(col>=0&&col<v->width&&row>=0&&row<rows)
                        cell(o,left+col*s,top+row*s,s,(unsigned)(uint16_t)p->extra+1);
                }
            }
    }
    return 0;
}
