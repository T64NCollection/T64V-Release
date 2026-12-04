#ifndef T64V_VITA_PROGRESS_CAPTURE_M966_H
#define T64V_VITA_PROGRESS_CAPTURE_M966_H
#include "t64v_vita_cold_loop_m614.h"
#include "../../romloader/t64v_progress_audio_boundary_m966.h"
#include "../recovered/marked_rows.h"
static inline T64VProgressSnapshotM966 progress_snapshot_m966(const T64VColdSessionM613 *n)
{
    T64VProgressSnapshotM966 o={0};
    const uint8_t *s=n->frame.setup.scene;
    o.state=n->state;o.pc=n->frame.worker.stop_pc;
    o.players=(uint16_t)t64v_read_be16(s+4);o.phase=(uint16_t)t64v_read_be16(s+20);
    o.roster=(uint16_t)t64v_read_be16(s+64);o.pause=(uint16_t)t64v_read_be16(s+70);
    o.choice=(uint16_t)t64v_read_be16(s+38);
    o.current=n->frame.setup.event;o.history=n->frame.worker.event_history;
    const uint8_t *b=NULL;
    for(unsigned i=0;i<4;++i){
        const uint8_t *p=n->frame.slot.boards[i];
        if(p[0x314]){
            o.boards|=1U<<i;
            if(p[0x32a])o.dead|=1U<<i;
            if(o.roster==(1U<<i))b=p;
        }
    }
    if(!b)return o;
    o.category=t64v_read_be16(b+0x2e6);o.type=t64v_read_be16(b+0x2e8);
    o.board_state=t64v_read_be16(b+0x31a);o.progress=t64v_read_be16(b+0x330);
    o.base=t64v_read_be16(b+0x332);o.enabled=t64v_read_be16(b+0x334);
    o.progress_current=t64v_read_be16(b+0x33a);o.pending=t64v_read_be16(b+0x33e);
    o.timer=t64v_read_be16(b+0x342);o.lines=t64v_read_be16(b+0x338);
    o.stage=t64v_read_be16(b+0x2ec);o.pieces=t64v_read_be16(b+0x2ea);
    o.pending_rows=t64v_read_be16(b+0x2f4);
    return o;
}
static inline uint32_t progress_filter_m966(T64VProgressSnapshotM966 before,
                            const T64VColdSessionM613 *n,const T64VSingleTickM546 *tick)
{
    uint32_t extra=0;
    if(tick->filtered_event&T64V_PROGRESS_EXTRA_MASK_M966){
        const T64VProgressBoundaryM966 b={before,progress_snapshot_m966(n),
            tick->from_pc,tick->next_pc,tick->branch,tick->filtered_event,1,0};
        if(t64v_progress_audio_boundary_m966(&b,&extra))extra=0;
    }
    return (tick->filtered_event&~T64V_PROGRESS_EXTRA_MASK_M966)|extra;
}
#endif
