#include "t64v_final_menu_m511.h"
#include "t64v_board_active_normal_internal.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_pad_feed_m551_internal.h"
#include "t64v_menu_geometry_internal.h"
#include <stdlib.h>
#include <string.h>
#define H(o) t64v_read_be16(s+(o))
#define W(o,v) t64v_write_be16(s+(o),(int16_t)(uint16_t)(v))
static int geometry(T64VRom *rom,uint8_t *s)
{
    T64VOriginalResourceNonemptyTail value;
    int rc=t64v_menu_record_metrics(rom,0x80048034U,2,s[0x149],&value);
    if(rc)return rc;
    /* 22214 swaps leaf output pointer order. 13CC0 uses the
     * position word at SP+36 and extent word at SP+32. */
    uint32_t pos=value.word0,extent=value.word1;
    uint8_t *g=s+72;
    int x=(int)((pos>>16)&0x7fffU)-1,y=(int)(pos&0x7fffU)-1;
    t64v_write_be16(g,1);t64v_write_be16(g+2,(int16_t)x);t64v_write_be16(g+4,(int16_t)y);
    t64v_write_be16(g+6,(int16_t)(((extent>>16)&0x7fffU)+2));
    t64v_write_be16(g+8,(int16_t)((extent&0x7fffU)+2));
    t64v_write_be16(g+10,(int16_t)(x-14));t64v_write_be16(g+12,(int16_t)y);
    g[22]=1;g[24]=1;return 0;
}
static int input(T64VRom *rom,T64VMultiFrameM505 *n,T64VFinalMenuM511 *r)
{
    uint8_t *s=n->setup.scene;
    uint32_t flags=r->sweep.saved_flags,chosen=flags&0x9000U;
    r->branch=1;
    if(chosen){
        n->setup.event|=0x800U;
        if(!s[0x149]){W(30,0);r->branch=2;}
        else {
            if(H(4)<2){W(30,11);W(8,1800);}
            else {W(24,H(20)+1);W(44,0);W(8,1800);}
            r->branch=3;
        }
    }else{
        chosen=flags&0x4c00U;
        if(((chosen&0x4000U) && !s[0x149]) || (chosen&0xc00U)){
            s[0x149]^=1;n->setup.event|=0x400U;
        }else chosen=0;
    }
    for(unsigned i=0;i<4;i++)if(n->slot.boards[i][0x314] &&
        ((uint16_t)t64v_read_be16(n->slot.boards[i]+0x322)&chosen)){
        W(62,i);break;
    }
    s[95]=(uint8_t)H(62);
    int rc=geometry(rom,s);if(rc)return rc;
    if(H(20)!=H(24) && H(4)>=2){W(62,0);W(64,0);}
    memcpy(n->entry.parent.source_scene_be64,s,64);
    n->entry.source_stop_pc=r->stop_pc=0x80015580U;return 0;
}
static int menu(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VFinalMenuM511 *out,int single,T64VPadFeedM551 *feed)
{
    if(!rom || !layout || !pads || !frame || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {layout,sizeof(*layout)},{pads,64},{frame,sizeof(*frame)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U ||
       (single?!t64v_board_single_retry_scene(frame->setup.scene):
        !t64v_board_final_menu_scene(frame->setup.scene)))return -1;
    for(unsigned i=0;i<4;i++)if(t64v_read_be16(frame->slot.boards[i]+0x324))return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return -1;*n=*frame;
    T64VFinalMenuM511 r={0};
    T64VBoardStartTailM480 tail={.event_filter=n->worker.event_history};
    T64VBoardStartEventsM481 events;T64VBoardStartProducerM482 producer;
    int rc=(single?t64v_rom_single_retry_sweep_m525:t64v_rom_final_menu_sweep_m511)(rom,&n->setup,&n->entry,&n->slot,layout,&n->worker,&n->audio,&r.sweep);
    if(rc)goto done;
    rc=input(rom,n,&r);if(rc)goto done;
    if(!single && r.branch!=1)goto publish;
    rc=(single?t64v_rom_single_retry_return_m525:t64v_rom_final_menu_return_m511)(rom,&n->setup,&n->entry,&n->slot,&n->finish);if(rc)goto done;
    rc=t64v_original_board_start_tail_m480(&n->setup,&n->entry,&n->finish,&tail);if(rc)goto done;
    r.filtered_event=tail.event_after;
    rc=t64v_rom_board_start_events_m481(rom,&n->setup,&n->entry,&tail,&n->audio,&events);if(rc)goto done;
    rc=t64v_original_board_start_producer_m482(&n->setup,&n->entry,&n->slot,&events,&n->graph,&producer);if(rc)goto done;
    rc=t64v_pad_suffix_m611(feed,n->setup.scene,&n->finish.global_seed,&n->finish.global_800dd554);if(rc)goto done;
    rc=t64v_pad_feed_m551(n->setup.input,pads,feed);if(rc)goto done;
    rc=t64v_rom_board_next_worker_m485(rom,&n->setup,&n->entry,&n->slot,&producer,&n->graph,&n->worker);if(rc)goto done;
    r.stop_pc=r.next_pc=n->worker.stop_pc;
    if(r.next_pc!=(single && r.branch==2?0x80015104U:
        single && r.branch==3?0x80015528U:0x80015510U)){rc=-1;goto done;}
publish:
    *frame=*n;*out=r;
done:
    free(n);return rc;
}
#undef H
#undef W

/* Confirmation deliberately stops before the tail; the staged caller
 * must finish that path with M512 and the same feed. */
int t64v_rom_final_menu_feed_m741(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VFinalMenuM511 *out,T64VPadFeedM551 *feed)
{
    return menu(rom,layout,pads,frame,out,0,feed);
}
int t64v_rom_final_menu_m511(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VFinalMenuM511 *out)
{
    return t64v_rom_final_menu_feed_m741(rom,layout,pads,frame,out,NULL);
}
int t64v_rom_single_retry_m525(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VFinalMenuM511 *out)
{
    return menu(rom,layout,pads,frame,out,1,NULL);
}

int t64v_rom_single_retry_feed_m551(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VFinalMenuM511 *out,T64VPadFeedM551 *feed)
{
    return menu(rom,layout,pads,frame,out,1,feed);
}
