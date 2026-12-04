#include "t64v_boot_publish_m607.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
int t64v_boot_publish_m607(T64VRom *rom,T64VMultiFrameM505 *frame,T64VBoardStartProducerM482 *out)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{frame,sizeof(*frame)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||frame->worker.stop_pc!=0x80015104U||
       frame->entry.source_stop_pc!=0x80020120U)return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    *n=*frame;n->audio.disabled=1;
    T64VBoardStartTailM480 tail={.event_filter=n->worker.event_history};
    T64VBoardStartEventsM481 events;
    T64VBoardStartResourceM483 audio={0};
    T64VBoardStartResourceReportM483 stop;
    T64VBoardStartProducerM482 p;
    int rc=t64v_original_board_start_tail_m480(&n->setup,&n->entry,&n->finish,&tail);
    if(!rc)rc=t64v_rom_board_start_events_m481(rom,&n->setup,&n->entry,&tail,&n->audio,&events);
    if(!rc&&events.stop_pc==0x800203b8U)
        rc=t64v_original_board_start_resource_m483(&n->setup,&n->entry,&events,&audio,&stop);
    if(!rc)rc=t64v_original_board_start_producer_m482(&n->setup,&n->entry,&n->slot,&events,&n->graph,&p);
    if(!rc){*frame=*n;*out=p;}
    free(n);return rc;
}
