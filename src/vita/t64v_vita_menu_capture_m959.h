#ifndef T64V_VITA_MENU_CAPTURE_M959_H
#define T64V_VITA_MENU_CAPTURE_M959_H
#include <stdbool.h>
#include "t64v_vita_cold_loop_m614.h"
#include "../../romloader/t64v_effect_menu_boundary_m958.h"
#include "../../romloader/t64v_join_setup_internal.h"
#include "../../romloader/t64v_outer_setup_m513.h"
#include "../recovered/marked_rows.h"
static inline int menu_phase_m959(unsigned p)
{
    return p==4||p==6||p==8||p==10;
}
static inline int menu_snapshot_context_m959(unsigned state,unsigned pc,unsigned phase,unsigned pause)
{
    if(pause)return 0;
    if(state==T64V_COLD_MENU_M613)return phase==3||menu_phase_m959(phase);
    if(state==T64V_COLD_RETURNED_TITLE_M712)return phase==3||phase==4;
    return state==T64V_COLD_LIVE_M613&&
        ((pc==0x8001fa70U&&phase==4)||
         (pc==0x8001fd18U&&menu_phase_m959(phase)&&phase!=4));
}
static inline T64VEffectMenuBoundaryM958 menu_before_m959(const T64VColdSessionM613 *n)
{
    int live=n->state==T64V_COLD_LIVE_M613;
    const uint8_t *s=live?n->frame.setup.scene:n->boot.worker.scene;
    return (T64VEffectMenuBoundaryM958){
        .before_state=n->state,.before_pc=live?n->frame.worker.stop_pc:0,
        .before_phase=(uint16_t)t64v_read_be16(s+20),
        .before_pause=(uint16_t)t64v_read_be16(s+70),
        .before_current=live?n->frame.setup.event:n->boot.worker.scene_event,
        .before_history=live?n->frame.worker.event_history:n->exchange.previous_event};
}
static inline int menu_context_m959(const T64VColdSessionM613 *n)
{
    T64VEffectMenuBoundaryM958 b=menu_before_m959(n);
    return menu_snapshot_context_m959(b.before_state,b.before_pc,b.before_phase,b.before_pause);
}
static inline void menu_capture_m959(T64VEffectMenuBoundaryM958 b,
            const T64VColdSessionM613 *n,T64VVitaColdReportM614 *r)
{
    T64VEffectMenuBoundaryM958 a=menu_before_m959(n);
    if(!menu_context_m959(n)){
        if(menu_snapshot_context_m959(b.before_state,b.before_pc,b.before_phase,b.before_pause))
            r->menu_retired_m959=1;
        r->menu_count_m959=0;
        return;
    }
    if(r->menu_retired_m959||r->menu_conflict_m959||
       !menu_snapshot_context_m959(b.before_state,b.before_pc,b.before_phase,b.before_pause))
        return;
    b.after_state=a.before_state;b.after_pc=a.before_pc;
    b.after_phase=a.before_phase;b.after_pause=a.before_pause;
    b.after_current=a.before_current;b.after_history=a.before_history;
    b.dispatched_scene=r->last.menu.dispatched_scene;
    b.from_pc=r->last.live.tick.from_pc;b.next_pc=r->last.live.tick.next_pc;
    b.filtered_event=r->last.live.tick.filtered_event;
    b.completed=1;
    uint32_t mask=0;
    if(t64v_effect_menu_boundary_m958(&b,&mask)||
       (mask&&r->menu_count_m959>=sizeof r->menu_events_m959/sizeof r->menu_events_m959[0])){
        r->menu_count_m959=0;r->menu_conflict_m959=1;
    }else if(mask)r->menu_events_m959[r->menu_count_m959++]=mask;
}
/* The final seat confirmation is still a menu effect. A retained join
 * may leave the menu on that exact tick, unlike ordinary menu clicks. */
static inline unsigned menu_join_before_m999(const T64VColdSessionM613 *n)
{
    const bool live=n->state==T64V_COLD_LIVE_M613;
    if(live ? n->frame.worker.stop_pc!=0x8001fd18U : n->state!=T64V_COLD_MENU_M613)
        return 0;
    const uint8_t *s=live?n->frame.setup.scene:n->boot.worker.scene;
    const int phase=t64v_read_be16(s+20);
    if(t64v_join_setup_selected(s)&&t64v_read_be16(s+22)==phase&&
       t64v_read_be16(s+42)==1&&t64v_read_be16(s+44)==1&&!t64v_read_be16(s+70))
        return (unsigned)phase;
    return 0;
}
static inline void menu_capture_join_m999(unsigned phase,const T64VColdSessionM613 *n,
        T64VVitaColdReportM614 *r)
{
    if(!phase)return;
    if(n->state==T64V_COLD_MENU_M613){
        const uint8_t *s=n->boot.worker.scene;
        if((unsigned)t64v_read_be16(s+22)==phase-1&&
           (unsigned)t64v_read_be16(s+24)==phase-1&&r->menu_count_m959&&
           (r->menu_events_m959[r->menu_count_m959-1]&0x800U))
            r->menu_join_phase_m999=phase;
    }else if(n->state==T64V_COLD_LIVE_M613){
        const T64VSingleTickM546 *tick=&r->last.live.tick;
        if(tick->from_pc==0x8001fd18U&&tick->next_pc==0x80015104U&&
           tick->branch==T64V_OUTER_SETUP_JOIN_START&&(tick->filtered_event&0x800U))
            r->menu_join_phase_m999=phase;
    }
}
static inline bool menu_join_round_m999(const T64VColdSessionM613 *n,unsigned phase)
{
    if(!phase)return false;
    if(n->state==T64V_COLD_MENU_M613){
        const uint8_t *s=n->boot.worker.scene;
        return t64v_join_setup_selected(s)&&(unsigned)t64v_read_be16(s+20)==phase&&
            (unsigned)t64v_read_be16(s+22)==phase-1;
    }
    if(n->state!=T64V_COLD_PUBLISHED_M613&&n->state!=T64V_COLD_LIVE_M613)
        return false;
    const uint8_t *s=n->frame.setup.scene;
    const uint32_t pc=n->frame.worker.stop_pc;
    return (unsigned)t64v_read_be16(s+20)==phase-1&&
        (pc==0x80015104U ||
         (t64v_read_be16(s+4)>=2&&(pc==0x80015150U||pc==0x800151b0U)));
}
#ifdef T64V_MENU_EXTRA_M965
#include "../../romloader/t64v_menu_extra_boundary_m965.h"
static inline T64VMenuExtraSnapshotM965 menu_extra_snapshot_m965(const T64VColdSessionM613 *n)
{
    T64VMenuExtraSnapshotM965 out={0};
    const int live=n->state==T64V_COLD_LIVE_M613;
    const uint8_t *s=live?n->frame.setup.scene:n->boot.worker.scene;
    (void)t64v_menu_extra_snapshot_m965(s,live?sizeof n->frame.setup.scene:sizeof n->boot.worker.scene,
                      live?n->frame.worker.flags_or:0,&out);
    return out;
}
static inline void menu_capture_extra_m965(T64VEffectMenuBoundaryM958 b,
        T64VMenuExtraSnapshotM965 before,const T64VColdSessionM613 *n,T64VVitaColdReportM614 *r)
{
    unsigned prior=r->menu_count_m959;
    menu_capture_m959(b,n,r);
    if(r->menu_retired_m959||r->menu_conflict_m959||!menu_context_m959(n)||
       !menu_snapshot_context_m959(b.before_state,b.before_pc,b.before_phase,b.before_pause))return;
    T64VEffectMenuBoundaryM958 a=menu_before_m959(n);
    b.after_state=a.before_state;b.after_pc=a.before_pc;
    b.after_phase=a.before_phase;b.after_pause=a.before_pause;
    b.after_current=a.before_current;b.after_history=a.before_history;
    b.dispatched_scene=r->last.menu.dispatched_scene;
    b.from_pc=r->last.live.tick.from_pc;b.next_pc=r->last.live.tick.next_pc;
    b.filtered_event=r->last.live.tick.filtered_event;b.completed=1;
    const T64VMenuExtraBoundaryM965 e={b,before,menu_extra_snapshot_m965(n),
                   r->last.menu.input_flags,r->last.live.tick.branch};
    uint32_t mask=0;
    if(t64v_menu_extra_boundary_m965(&e,&mask)||
       (mask&&(r->menu_count_m959!=prior||r->menu_count_m959>=8))){
        r->menu_count_m959=0;r->menu_conflict_m959=1;
    }else if(mask)r->menu_events_m959[r->menu_count_m959++]=mask;
}
#endif
static inline void menu_publish_m959(const T64VColdSessionM613 *n,T64VVitaColdReportM614 *r)
{
    if(r->update_status||r->draw_status||r->telemetry_status<0||!r->completed||
       r->menu_conflict_m959){
        r->menu_join_phase_m999=0;
        r->menu_count_m959=0;
        return;
    }
    if(!menu_join_round_m999(n,r->menu_join_phase_m999))r->menu_join_phase_m999=0;
    if(r->menu_retired_m959||!menu_context_m959(n))r->menu_count_m959=0;
}
#endif
