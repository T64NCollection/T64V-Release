#include "scene_rdp_packets_m651.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
typedef struct {
    uint32_t op,arg,size_op,size_arg;
} Tile;
static int mode(uint32_t op,uint32_t arg,uint32_t *value)
{
    unsigned shift=(op>>8)&255U,bits=op&255U;
    if(!bits||shift>=32||bits>32-shift)return -1;
    uint32_t mask=bits==32?UINT32_MAX:((UINT32_C(1)<<bits)-1U)<<shift;
    *value=(*value&~mask)|(arg&mask);return 0;
}
static int packets(const uint32_t *in,size_t count,T64VRdpRectM651 *out,size_t capacity,T64VRdpReportM651 *report,int disposable)
{
    if(count%2||count>2000000U||capacity>1000000U||!capacity)return -1;
    const T64VBoardBuffer rr[]={{in,count*4U},{out,capacity*sizeof(*out)},{report,sizeof(*report)}};
    if(!t64v_board_buffers_disjoint(rr,3))return -1;
    T64VRdpRectM651 *records=disposable?out:malloc(capacity*sizeof(*out));if(!records)return -1;
    /* Source loads address 64-bit TMEM words. Retain latest texture-load
       descriptor per base. This is a command dependency view, not TMEM
       simulation or an assertion about overlapping transfers. */
    T64VRdpLoadM651 loaded[512], palette = {0};
    uint8_t loaded_valid[512] = {0};
    Tile tile[8]={0};uint32_t image_op=0,image=0,hi=0,lo=0,combine_op=0,combine_arg=0,prim=UINT32_MAX;
    T64VRdpReportM651 r={0};int rc=-1;
    for(size_t i=0;i<count;i+=2){
        uint32_t op=in[i],arg=in[i+1];unsigned kind=op>>24,t=(arg>>24)&7U;
        switch(kind){
        case 0xba: if(mode(op,arg,&hi))goto done;break;
        case 0xb9: if(mode(op,arg,&lo))goto done;break;
        case 0xfc: combine_op=op;combine_arg=arg;break;
        case 0xfa: prim=arg;break;
        case 0xfd: image_op=op;image=arg;break;
        case 0xf5: tile[t].op=op;tile[t].arg=arg;break;
        case 0xf2: tile[t].size_op=op;tile[t].size_arg=arg;break;
        case 0xf0: case 0xf3: case 0xf4:{
            if(!image_op||!tile[t].op||image<0x80000000U||image>=0x80400000U)goto done;
            T64VRdpLoadM651 load={image_op,image,tile[t].op,tile[t].arg,op,arg};
            if(kind==0xf0){palette=load;r.palette_loads++;}
            else {
                unsigned slot = tile[t].op & 511U;
                loaded[slot] = load;
                loaded_valid[slot] = 1;
                if(kind==0xf3)r.block_loads++;else r.tile_loads++;
            }
            break;
        }
        case 0xe4:{
            unsigned slot = tile[t].op & 511U;
            if(count-i<6||in[i+2]!=0xb4000000U||in[i+4]!=0xb3000000U||r.rectangles>=capacity||
               !tile[t].op||!tile[t].size_op||!loaded_valid[slot])goto done;
            T64VRdpRectM651 *q=&records[r.rectangles++];
            q->command_index=(uint32_t)i;memcpy(q->rectangle,in+i,24);
            q->tile_op=tile[t].op;q->tile_arg=tile[t].arg;q->size_op=tile[t].size_op;q->size_arg=tile[t].size_arg;
            q->mode_high=hi;q->mode_low=lo;q->combine_op=combine_op;q->combine_arg=combine_arg;q->primitive_rgba=prim;
            q->texture=loaded[slot];q->palette=palette;i+=4;break;
        }
        case 0xe6:case 0xe7:case 0xe8:break;
        default:goto done;
        }
    }
    if(!disposable)memcpy(out,records,r.rectangles*sizeof(*out));
    *report=r;rc=0;
done:if(!disposable)free(records);return rc;
}

int t64v_rdp_packets_m651(const uint32_t *in,size_t count,T64VRdpRectM651 *out,size_t capacity,T64VRdpReportM651 *report)
{
    return packets(in,count,out,capacity,report,0);
}
int t64v_rdp_packets_scratch_m666(const uint32_t *in,size_t count,T64VRdpRectM651 *out,size_t capacity,T64VRdpReportM651 *report)
{
    return packets(in,count,out,capacity,report,1);
}
