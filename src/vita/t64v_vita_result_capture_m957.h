#ifndef T64V_VITA_RESULT_CAPTURE_M957_H
#define T64V_VITA_RESULT_CAPTURE_M957_H
#include "t64v_vita_cold_loop_m614.h"
#include "../../romloader/t64v_effect_result_boundary_m956.h"
#include "../../romloader/t64v_multiplayer_audio_boundary_m960.h"
#include "../recovered/marked_rows.h"

/* This helper is used only by the explicit result-audio profile.
 * Observe committed worker state without mutating the owner. */
static inline T64VEffectResultBoundaryM956 result_before_m957(const T64VColdSessionM613 *n)
{
    T64VEffectResultBoundaryM956 b={.before_state=n->state};
    if(n->state==T64V_COLD_LIVE_M613){
        const uint8_t *s=n->frame.setup.scene;
        b.before_pc=n->frame.worker.stop_pc;
        b.before_players=(uint16_t)t64v_read_be16(s+4);
        b.before_phase=(uint16_t)t64v_read_be16(s+20);
        b.before_pause=(uint16_t)t64v_read_be16(s+70);
        b.previous_history=n->frame.worker.event_history;
        b.previous_current=n->frame.setup.event;
    }
    return b;
}
static inline int result_context_m957(const T64VColdSessionM613 *n,uint32_t bit)
{
    if(n->state!=T64V_COLD_LIVE_M613||n->frame.worker.stop_pc!=0x800153f4U)
        return 0;
    const uint8_t *s=n->frame.setup.scene;
    unsigned players=(uint16_t)t64v_read_be16(s+4),selector=(uint16_t)t64v_read_be16(s+32);
    unsigned phase=(uint16_t)t64v_read_be16(s+20);
    return !t64v_read_be16(s+70)&&
        ((bit==0x200U&&phase==5&&players==1&&selector==10)||
         (bit==0x100U&&t64v_multi_phase_supported_m960(phase,players)&&selector==7));
}
static inline void result_capture_m957(T64VEffectResultBoundaryM956 b,
        const T64VColdSessionM613 *n,T64VVitaColdReportM614 *report)
{
    if(b.before_state!=T64V_COLD_LIVE_M613||b.before_pc!=0x800151b0U||
       n->state!=T64V_COLD_LIVE_M613||n->frame.worker.stop_pc!=0x800153f4U)
        return;
    const uint8_t *s=n->frame.setup.scene;
    const T64VSingleTickM546 *tick=&report->last.live.tick;
    b.after_state=n->state;
    b.after_pc=n->frame.worker.stop_pc;
    b.after_players=(uint16_t)t64v_read_be16(s+4);
    b.after_phase=(uint16_t)t64v_read_be16(s+20);
    b.after_pause=(uint16_t)t64v_read_be16(s+70);
    b.result_selector=(uint16_t)t64v_read_be16(s+32);
    b.committed_history=n->frame.worker.event_history;
    b.committed_current=n->frame.setup.event;
    b.report_from_pc=tick->from_pc;b.report_next_pc=tick->next_pc;
    b.branch=tick->branch;b.filtered_event=tick->filtered_event;
    b.completed=1;
    /* The native source audio records are deliberately disabled. That
     * flag describes the unimplemented N64 mixer, not a user mute.
     * M843 SILENCE still permits original effects. */
    uint32_t bit=0;
    int rc=t64v_effect_result_boundary_m956(&b,&bit);
    if(rc || (bit&&report->original_result_m957)){
        report->original_result_conflict_m957=1;
        report->original_result_m957=0;
    }else if(bit&&!report->original_result_conflict_m957)
        report->original_result_m957=bit;
}
static inline void result_publish_m957(const T64VColdSessionM613 *n,T64VVitaColdReportM614 *report)
{
    if(report->update_status||report->draw_status||report->telemetry_status<0||
       !report->completed||report->original_result_conflict_m957||
       !result_context_m957(n,report->original_result_m957))
        report->original_result_m957=0;
}
#endif
