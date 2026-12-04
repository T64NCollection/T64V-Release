#include "t64v_boot_game_m609.h"
#include "../../romloader/t64v_boot_render_m608.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../romloader/t64v_join_setup_internal.h"
#include "../recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static int published(const T64VMultiFrameM505 *f)
{
    int p=t64v_read_be16(f->setup.scene+20);
    return (p==5||p==7||p==9)&&f->entry.source_stop_pc==0x80020570U&&
        f->entry.source_handler_caller_ra==0x80020570U&&
        f->worker.stop_pc==0x80015104U&&f->slot.index==4&&
        f->slot.active_ordinal==1&&t64v_read_be16(f->setup.scene+70)==1&&
        t64v_read_be16(f->setup.scene+30)==2;
}
/* Cold multiplayer has a separate publication contract. Board
 * records remain in physical port order even when participants are sparse. */
static int join_boards(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    unsigned count=(uint16_t)t64v_read_be16(s+4),mask=(uint16_t)t64v_read_be16(s+64),n=0;
    if(count<2U||count>4U||mask>15U||t64v_read_be16(s+6)!=1||f->slot.active_ordinal!=count||
       t64v_read_be16(s+66)||memcmp(s,f->entry.parent.source_scene_be64,64))return 0;
    for(unsigned bits=mask;bits;bits&=bits-1U)n++;
    if(n!=count||(t64v_read_be16(s+40)==2&&count!=2U))return 0;
    for(unsigned i=0;i<4U;i++){
        uint32_t a=f->entry.parent.source_player_addresses[i];
        if(a<0x80000000U||a>0x80800000U-2292U||(a&3U)||
           t64v_read_be16(f->slot.boards[i]+0x312)!=(int)i||
           f->slot.boards[i][0x314]!=((mask>>i)&1U))return 0;
        for(unsigned j=0;j<i;j++){
            uint32_t b=f->entry.parent.source_player_addresses[j];
            if(a<b+2292U&&b<a+2292U)return 0;
        }
    }
    return f->slot.current_board==f->entry.parent.source_player_addresses[3];
}
static int join_published(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    const int setup_phase=t64v_join_setup_phase(s),play_phase=setup_phase-1;
    return t64v_join_choice_selected(s)&&
        t64v_read_be16(s+18)==setup_phase&&t64v_read_be16(s+20)==play_phase&&
        t64v_read_be16(s+22)==play_phase&&t64v_read_be16(s+24)==play_phase&&
        t64v_read_be16(s+26)==setup_phase&&
        !t64v_read_be16(s+28)&&t64v_read_be16(s+30)==2&&
        t64v_read_be16(s+42)==1&&t64v_read_be16(s+44)==1&&
        !t64v_read_be16(s+68)&&t64v_read_be16(s+70)==1&&
        f->entry.source_stop_pc==0x80020570U&&
        f->entry.source_handler_caller_ra==0x80020570U&&
        f->entry.parent.source_selected_pc==0x80015104U&&
        f->worker.stop_pc==0x80015104U&&f->slot.index==4U&&
        f->slot.stop_pc==0x80012db4U&&join_boards(f);
}
static int submit(const T64VMultiFrameM505 *f,T64VBootServiceM596 *s,int join)
{
    const T64VBoardBuffer r[]={{f,sizeof(*f)},{s,sizeof(*s)}};
    if(!t64v_board_buffers_disjoint(r,2)||!(join?join_published(f):published(f)))return -1;
    if(s->queued_resource||s->render.transition.gate.busy||!f->finish.global_800dd554)return 1;
    s->queued_resource=f->finish.global_800dd554;
    return 0;
}
static int deliver(T64VRom *rom,T64VMultiFrameM505 *f,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,int join)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{f,sizeof(*f)},{s,sizeof(*s)},{d,sizeof(*d)}};
    if(!t64v_board_buffers_disjoint(r,5)||!(join?join_published(f):published(f))||d->complete!=1||
       !s->queued_resource||s->queued_resource!=f->finish.global_800dd554||
       s->render.transition.gate.busy)return -1;
    T64VBootWorkerM580 w={0};
    w.output_pending=1;w.globals.resource=s->queued_resource;w.globals.seed=f->finish.global_seed;
    int rc=t64v_boot_render_acquire_m608(rom,&w,&s->render,d->payload,d->scratch);
    if(!rc){s->queued_resource=0;f->finish.global_seed=w.globals.seed;f->finish.global_800dd554=w.globals.resource;}
    return rc;
}
static int next(T64VRom *rom,T64VMultiFrameM505 *f,
    const T64VBoardStartProducerM482 *p,const T64VBootServiceM596 *s,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],int join)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{f,sizeof(*f)},
        {p,sizeof(*p)},{s,sizeof(*s)},{clock,sizeof(*clock)},{raw,4*sizeof(*raw)}};
    if(!t64v_board_buffers_disjoint(r,7)||!(join?join_published(f):published(f))||s->queued_resource||
       f->finish.global_800dd554||clock->initialized>1)return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    *n=*f;T64VSessionInputClockM549 c=*clock;
    uint8_t pads[64];int rc=t64v_session_input_m549(&c,n->setup.input,raw,pads);
    if(!rc){memcpy(n->setup.input,pads,64);
        rc=t64v_rom_board_next_worker_m485(rom,&n->setup,&n->entry,&n->slot,p,&n->graph,&n->worker);}
    if(!rc&&n->worker.stop_pc!=0x80015150U)rc=-1;
    if(!rc&&join&&(!join_boards(n)||n->entry.source_stop_pc!=0x80015150U||
       n->entry.parent.source_selected_pc!=0x80015150U||
       t64v_read_be16(n->setup.scene+20)!=t64v_read_be16(f->setup.scene+20)||
       t64v_read_be16(n->setup.scene+28)!=2||
       t64v_read_be16(n->setup.scene+30)!=2||t64v_read_be16(n->setup.scene+70)!=1))rc=-1;
    if(!rc){*f=*n;*clock=c;}
    free(n);return rc;
}

int t64v_boot_game_submit_m609(const T64VMultiFrameM505 *f,T64VBootServiceM596 *s)
{return submit(f,s,0);}
int t64v_boot_join_game_submit_m734(const T64VMultiFrameM505 *f,T64VBootServiceM596 *s)
{return submit(f,s,1);}
int t64v_boot_game_deliver_m609(T64VRom *rom,T64VMultiFrameM505 *f,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d)
{return deliver(rom,f,s,d,0);}
int t64v_boot_join_game_deliver_m734(T64VRom *rom,T64VMultiFrameM505 *f,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d)
{return deliver(rom,f,s,d,1);}
int t64v_boot_game_next_m609(T64VRom *rom,T64VMultiFrameM505 *f,
    const T64VBoardStartProducerM482 *p,const T64VBootServiceM596 *s,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4])
{return next(rom,f,p,s,clock,raw,0);}
int t64v_boot_join_game_next_m734(T64VRom *rom,T64VMultiFrameM505 *f,
    const T64VBoardStartProducerM482 *p,const T64VBootServiceM596 *s,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4])
{return next(rom,f,p,s,clock,raw,1);}
