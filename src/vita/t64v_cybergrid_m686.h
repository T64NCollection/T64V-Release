#ifndef T64V_CYBERGRID_M686_H
#define T64V_CYBERGRID_M686_H
/* T64V gold perspective grid. Render the left and right panels as one texture. */
#include <stdint.h>
#include <stddef.h>
#define T64V_GRID_W 120
#define T64V_GRID_H 544
#define T64V_GRID_ATLAS_W 240
#define T64V_GRID_RGB(r,g,b) (0xff000000U|((uint32_t)(b)<<16)|((uint32_t)(g)<<8)|(uint32_t)(r))
static inline void t64v_grid_build_m686(uint32_t *p,size_t stride,int panel_width,int bevel)
{
    static const int offsets[]={0,8,18,32,50,72,98,128,162,200,242,272};
    const uint32_t minor=T64V_GRID_RGB(22,18,12),major=T64V_GRID_RGB(29,24,17);
    const uint32_t horizon=T64V_GRID_RGB(33,27,19);
    for(int side=0;side<2;side++){
        uint32_t *panel=p+side*panel_width;
        for(int y=0;y<T64V_GRID_H;y++)for(int x=0;x<panel_width;x++)
            panel[y*stride+x]=T64V_GRID_RGB(5,7,9);
        for(unsigned i=0;i<sizeof(offsets)/sizeof(offsets[0]);i++){
            int off=offsets[i],y0=272-off,y1=272+off;
            uint32_t c=i==0?horizon:i%3==0?major:minor;
            for(int x=0;x<panel_width;x++){
                if(y0>=0)panel[y0*stride+x]=c;
                if(off&&y1<T64V_GRID_H)panel[y1*stride+x]=c;
            }
        }
        for(int i=0;i<=8;i++){
            int x=side?panel_width-1:0,y=i*543/8,x1=side?-96:panel_width+96,y1=272;
            int dx=x1>x?x1-x:x-x1,dy=y1>y?y1-y:y-y1;
            int sx=x<x1?1:-1,sy=y<y1?1:-1,err=dx-dy;
            uint32_t c=(i==0||i==4||i==8)?major:minor;
            for(;;){
                if(x>=0&&x<panel_width&&y>=0&&y<544)panel[y*stride+x]=c;
                if(x==x1&&y==y1)break;
                int e2=err*2;
                if(e2>-dy){err-=dy;x+=sx;}
                if(e2<dx){err+=dx;y+=sy;}
            }
        }
        if(bevel)for(int y=0;y<544;y++){
            uint32_t *row=panel+y*stride;
            row[side?panel_width-1:0]=T64V_GRID_RGB(3,4,5);
            row[side?2:panel_width-3]=T64V_GRID_RGB(12,16,20);
            row[side?1:panel_width-2]=T64V_GRID_RGB(20,26,32);
            row[side?0:panel_width-1]=T64V_GRID_RGB(30,38,46);
        }
    }
}
#endif
