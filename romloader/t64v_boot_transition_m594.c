#include "t64v_boot_transition_m594_internal.h"
#include "t64v_board_buffers_internal.h"
#include <string.h>
static unsigned index_transform(unsigned index,unsigned kind)
{
    unsigned x=index&7U,y=(index>>3)&7U;
    if(kind&1U)x^=7U;
    if(kind&2U)y^=7U;
    return (kind&4U)?8U*x+y:8U*y+x;
}
static void block(uint8_t *dst,const uint8_t *src,unsigned offset,unsigned rows,
    unsigned cols,unsigned row_stride,unsigned col_stride,unsigned bytes)
{
    for(unsigned y=0;y<rows;y++)for(unsigned x=0;x<cols;x++){
        unsigned o=offset+y*row_stride+x*col_stride;
        memcpy(dst+o,src+o,bytes);
    }
}
static unsigned base(unsigned i) {return 2U*((i>>3)*320U+(i&7U));}
static void tile(uint8_t *dst,const uint8_t *src,unsigned i,unsigned mode)
{
    if(mode==3){
        for(unsigned h=0;h<2;h++)for(unsigned q=0;q<2;q++){
            unsigned o=9600U*((i>>3)^(4U*h))+20U*((i&7U)+8U*h)+76800U*q;
            block(dst,src,o,30,1,320,0,20);
        }
        return;
    }
    if(mode==4||mode==5||mode==9){
        unsigned mask=mode==5?2U:mode==9?1U:3U;
        for(unsigned h=0;h<4;h++){
            unsigned f=h&mask,j=i^((f&1U)?7U:0U)^((f&2U)?56U:0U);
            unsigned o=base(j)+((h&1U)?16U:0U)+((h&2U)?5120U:0U);
            block(dst,src,o,15,20,10240,32,2);
        }
        return;
    }
    if(mode==6){block(dst,src,2U*base(i),15,40,10240,32,4);return;}
    if(mode==7){
        for(unsigned h=0;h<2;h++)block(dst,src,base(i^(h*4U))+5120U*h,15,40,10240,16,2);
        return;
    }
    if(mode==8){
        for(unsigned h=0;h<2;h++)block(dst,src,base(i^(h*32U))+16U*h,30,20,5120,32,2);
        return;
    }
    if(mode==10||mode==11){block(dst,src,base(i),30,40,5120,16,2);return;}
    if(mode==12||mode==13){
        unsigned x=i&7U,y=i>>3;
        for(unsigned h=0;h<2;h++){
            block(dst,src,2U*(320U*y+2U*x)+(h?10272U:0U),10,10,15360,64,4);
            unsigned o=2U*(640U*y+x)+(h?32U:5120U);
            block(dst,src,o,10,20,15360,64,2);
            block(dst,src,o+16U,10,20,15360,64,2);
        }
        return;
    }
    if(mode==14||mode==15){
        unsigned x=i&7U,y=i>>3;
        static const unsigned offsets[]={5136U,10272U,0U};
        for(unsigned h=0;h<3;h++)block(dst,src,2U*(320U*y+2U*(x^7U))+offsets[h],10,10,15360,64,4);
        for(unsigned h=0;h<2;h++){
            block(dst,src,2U*(640U*y+x)+(h?48U:5120U),10,20,15360,64,2);
            block(dst,src,base(i)+(h?32U:10256U),10,10,15360,64,2);
        }
        return;
    }
    unsigned stride=mode==0?640U:mode==1?160U:320U;
    unsigned rows=mode==1?60U:30U,bytes=stride/8U;
    unsigned offset=(i&7U)*bytes+(i>>3)*rows*stride;
    unsigned halves=mode?2U:1U;
    for(unsigned h=0;h<halves;h++)
        for(unsigned y=0;y<rows;y++){
            unsigned o=offset+h*76800U+y*stride;
            memcpy(dst+o,src+o,bytes);
        }
}
static int release(void *ctx, uint32_t heap, uint32_t address)
{
    const uint32_t *scratch_address = ctx;
    return heap == 0x80270800U && address == *scratch_address ? 0 : -1;
}

int t64v_boot_render_prepare_step_m860(const T64VBootWorkerM580 *w,
    const T64VBootRenderM593 *g, T64VBootRenderStepM860 *out)
{
    if (g->selector > 1) return -1;
    if (w->output_pending || !w->auxiliary_busy) return 1;
    const T64VBootResourceInitM591 *t = &g->transition;
    if (t->gate.counter >= 64) return 1;
    unsigned current = g->selector, other = current ^ 1U;
    uint32_t scratch_address = g->scratch_address;
    if (!scratch_address || !g->slot_address[current] || !g->slot_address[other] ||
        g->slot_address[current] == g->slot_address[other] ||
        scratch_address == g->slot_address[current] || scratch_address == g->slot_address[other] ||
        t->gate.busy != g->slot_address[current] || w->auxiliary_busy != t->gate.busy ||
        t->gate.previous != g->slot_address[other] || t->gate.scratch != scratch_address ||
        (t->mirror && t->mirror != scratch_address && t->mirror != t->gate.busy)) return -1;

    T64VBootRenderStepM860 step = {.gate = t->gate};
    if (step.gate.counter == 63) {
        step.display_guest = step.gate.previous;
    } else {
        if (t->mode > 15 || t->pattern_kind > 7 ||
            (t->previous_index != UINT32_MAX && t->previous_index >= 64)) return -1;
        step.next_tile = index_transform(t->pattern[step.gate.counter], t->pattern_kind);
        step.display_guest = step.gate.scratch == t->mirror ? step.gate.busy : step.gate.scratch;
    }
    if (t64v_boot_resource_advance_m590(&step.gate, release, &scratch_address)) return -1;
    *out = step;
    return 0;
}

void t64v_boot_render_commit_step_m860(T64VBootRenderM593 *g,
    const T64VBootRenderStepM860 *step, uint32_t *display_guest)
{
    T64VBootResourceInitM591 *t = &g->transition;
    if (!step->gate.busy) {
        g->scratch_address = 0;
    } else {
        uint8_t *dest = step->display_guest == t->gate.busy ? g->slot[g->selector] : g->scratch;
        const uint8_t *source = g->slot[g->selector ^ 1U];
        if (t->previous_index != UINT32_MAX)
            tile(dest, source, t->previous_index, t->mode);
        tile(dest, source, step->next_tile, t->mode);
        g->prior_tile = t->previous_index;
        t->previous_index = step->next_tile;
        t->mirror = step->display_guest;
    }
    t->gate = step->gate;
    *display_guest = step->display_guest;
}

int t64v_boot_render_step_m594(T64VBootWorkerM580 *w, T64VBootRenderM593 *g,
    uint32_t *out)
{
    const T64VBoardBuffer r[] = {{w,sizeof(*w)},{g,sizeof(*g)},{out,sizeof(*out)}};
    if (!t64v_board_buffers_disjoint(r,3)) return -1;
    T64VBootRenderStepM860 step;
    int rc = t64v_boot_render_prepare_step_m860(w, g, &step);
    if (rc) return rc;
    t64v_boot_render_commit_step_m860(g, &step, out);
    w->auxiliary_busy = step.gate.busy;
    return 0;
}
