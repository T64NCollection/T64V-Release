#ifndef T64V_VITA_MULTI_CAPTURE_M961_H
#define T64V_VITA_MULTI_CAPTURE_M961_H
#include "t64v_vita_cold_loop_m614.h"
#include "../../romloader/t64v_multiplayer_audio_boundary_m960.h"
#include "../recovered/marked_rows.h"
#ifdef T64V_SURVIVOR_AUDIO_M962
#include "../../romloader/t64v_survivor_audio_boundary_m962.h"
#ifdef T64V_ATTACK_AUDIO_M964
#include "../../romloader/t64v_attack_audio_boundary_m963.h"
#endif
#endif

static inline T64VMultiAudioSnapshotM960 multi_snapshot_m961(const T64VColdSessionM613 *n)
{
    T64VMultiAudioSnapshotM960 b={.state=n->state};
    if(n->state==T64V_COLD_LIVE_M613){
        const uint8_t *s=n->frame.setup.scene;
        b.pc=n->frame.worker.stop_pc;
        b.players=(uint16_t)t64v_read_be16(s+4);
        b.phase=(uint16_t)t64v_read_be16(s+20);
        b.pause=(uint16_t)t64v_read_be16(s+70);
        b.choice=(uint16_t)t64v_read_be16(s+38);
        b.roster=(uint16_t)t64v_read_be16(s+64);
        b.eliminated=(uint16_t)t64v_read_be16(s+66);
        b.history=n->frame.worker.event_history;b.current=n->frame.setup.event;
        for(unsigned i=0;i<4;++i)if(n->frame.slot.boards[i][0x314])b.boards|=1U<<i;
    }
    return b;
}
static inline uint32_t multi_dead_m961(const T64VColdSessionM613 *n)
{
#ifdef T64V_SURVIVOR_AUDIO_M962
    uint32_t dead=0;
    if(n->state==T64V_COLD_LIVE_M613)
        for(unsigned i=0;i<4;++i)
            if(n->frame.slot.boards[i][0x314]&&n->frame.slot.boards[i][0x32a])
                dead|=1U<<i;
    return dead;
#else
    (void)n;return 0;
#endif
}
static inline int multi_scope_m961(T64VMultiAudioSnapshotM960 b,uint32_t dead)
{
#ifdef T64V_SURVIVOR_AUDIO_M962
    return t64v_survivor_audio_scope_m962(&b,dead);
#else
    (void)dead;
    unsigned count=0;
    for(unsigned i=0;i<4;++i)count+=(b.roster>>i)&1U;
    return b.state==T64V_COLD_LIVE_M613&&b.pc==0x800151b0U&&
        t64v_multi_phase_supported_m960(b.phase,b.players)&&b.roster<=15&&count==b.players&&
        b.roster==b.boards&&!b.eliminated&&b.choice<=5&&
        (!b.pause||(b.pause<=4&&(b.roster&(1U<<(b.pause-1)))));
#endif
}
static inline int multi_same_round_m961(T64VMultiAudioSnapshotM960 b,uint32_t bd,T64VMultiAudioSnapshotM960 a,uint32_t ad)
{
    return multi_scope_m961(b,bd)&&multi_scope_m961(a,ad)&&b.phase==a.phase&&
        b.roster==a.roster&&b.choice==a.choice&&!(b.eliminated&~a.eliminated);
}
static inline void multi_capture_m961(T64VMultiAudioSnapshotM960 b,uint32_t bd,
        const T64VColdSessionM613 *n,T64VVitaColdReportM614 *r)
{
    T64VMultiAudioSnapshotM960 a=multi_snapshot_m961(n);
    uint32_t ad=multi_dead_m961(n);
    if(multi_scope_m961(b,bd)&&!multi_same_round_m961(b,bd,a,ad)){
        r->multi_retired_m961=1;
        r->multi_start_m961=r->multi_count_m961=0;
    }
    if(multi_same_round_m961(b,bd,a,ad)&&(b.pause||a.pause)){
        r->multi_suspended_m961=1;
        r->multi_count_m961=0;
    }
    if(r->multi_conflict_m961||r->multi_retired_m961)return;
    const T64VSingleTickM546 *t=&r->last.live.tick;
    T64VMultiAudioBoundaryM960 in={.before=b,.after=a,.from_pc=t->from_pc,
        .next_pc=t->next_pc,.branch=t->branch,.mask=t->filtered_event,.completed=1};
    T64VMultiAudioPlanM960 plan;
#ifdef T64V_SURVIVOR_AUDIO_M962
    const T64VSurvivorAudioBoundaryM962 survivor={in,bd,ad};
    int rc=t64v_survivor_audio_boundary_m962(&survivor,&plan);
#ifdef T64V_ATTACK_AUDIO_M964
    if(!rc){
        uint32_t extra=0;
        rc=t64v_attack_audio_boundary_m963(&survivor,&extra);
        if(!rc)plan.effects_mask|=extra;
    }
#endif
#else
    int rc=t64v_multiplayer_audio_boundary_m960(&in,&plan);
#endif
    if(rc||
       (plan.ready_track!=T64V_MULTI_NO_START_M960&&r->multi_start_m961)||
       (plan.effects_mask&&r->multi_count_m961>=8)){
        r->multi_conflict_m961=1;r->multi_start_m961=r->multi_count_m961=0;
        return;
    }
    if(plan.ready_track!=T64V_MULTI_NO_START_M960){
        r->multi_start_m961=a.roster;r->multi_choice_m961=a.choice;
    }
    if(plan.effects_mask&&!r->multi_suspended_m961)
        r->multi_events_m961[r->multi_count_m961++]=plan.effects_mask;
}
static inline void multi_publish_m961(const T64VColdSessionM613 *n,T64VVitaColdReportM614 *r)
{
    T64VMultiAudioSnapshotM960 a=multi_snapshot_m961(n);
    if(!r->completed||r->update_status||r->draw_status||r->telemetry_status<0||
       r->multi_conflict_m961||r->multi_retired_m961||!multi_scope_m961(a,multi_dead_m961(n))){
        r->multi_count_m961=r->multi_start_m961=0;
    }
    if(r->multi_suspended_m961||a.pause)r->multi_count_m961=0;
    if(r->multi_start_m961&&(a.roster!=r->multi_start_m961||a.choice!=r->multi_choice_m961||a.eliminated))
        r->multi_start_m961=r->multi_count_m961=0;
}
#endif
