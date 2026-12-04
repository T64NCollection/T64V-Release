#include "scene_board_palettes_m653.h"
static unsigned channel(unsigned a,unsigned b,unsigned mask,unsigned i,unsigned delta)
{
    if(a&b&mask)return 31;
    if((a^b)&mask)return a&mask?31-i:i+23-delta;
    return 23-delta;
}
static void color(uint8_t *dst,unsigned a,unsigned b,unsigned i,unsigned delta)
{
    unsigned v=(channel(a,b,4,i,delta)<<11)|(channel(a,b,2,i,delta)<<6)|(channel(a,b,1,i,delta)<<1)|1U;
    dst[0]=(uint8_t)(v>>8);dst[1]=(uint8_t)v;
}
int t64v_board_palettes_m653(uint8_t *out,size_t n)
{
    if(!out||n<T64V_BOARD_PALETTE_BYTES_M653)return -1;
    static const unsigned order[6]={5,1,3,2,6,4},start[4]={2,0,3,4};
    for(unsigned player=0;player<4;player++){
        unsigned k=start[player];
        for(unsigned block=0;block<6;block++){
            unsigned a=order[k],b=order[(k+1)%6U];
            for(unsigned i=0;i<16;i++){
                if(!player)color(out+block*32U+i*2U,a,b,i,8);
                if(i<8)color(out+192U+player*96U+block*16U+i*2U,a,b,i,0);
            }
            k=(k+1)%6U;
        }
    }
    return 0;
}
