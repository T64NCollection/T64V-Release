#include "t64v_boot_live_m611.h"
#include "../../romloader/t64v_join_setup_internal.h"
#include "../../romloader/t64v_session_feed_m551_internal.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../romloader/t64v_boot_render_m599_internal.h"
#include "../../romloader/t64v_boot_transition_m594_internal.h"
#include "../../romloader/t64v_board_active_normal_internal.h"
#include "../recovered/marked_rows.h"
#include "../recovered/scene_input_aggregate.h"
#include "../recovered/scene_update_controller_copy.h"
#include <stdlib.h>
#include <string.h>
enum Route { SINGLE, JOIN_WAIT, JOIN_ACTIVE, JOIN_PAUSE, JOIN_RESTART, JOIN_ROUND, JOIN_DECISION, JOIN_FINAL, JOIN_OUTER, JOIN_SWITCH };
enum RenderChange { RENDER_IDLE, RENDER_STEP, RENDER_DELIVERY };
struct T64VLiveWorkspaceM673 {
    T64VRom *rom;
    T64VMultiFrameM505 frame;
    T64VRoundAudioM510 audio;
    T64VBoardCreateLayoutM474 layout;
    T64VBoardDisplayArenaM475 arena;
    uint8_t backing[0x700];
    T64VHighscoreSaveM524 save;
    union {
        T64VBootRenderDeliveryM861 delivery;
        T64VBootRenderStepM860 step;
    } render;
    const T64VBootServiceM596 *original;
    uint32_t queued;
    enum RenderChange render_change;
    T64VLiveWorkspaceReportM673 stats;
    T64VBootDeliveryM596 delivery;
    T64VSessionInputClockM549 clock;
    T64VRawPad raw[4];
    T64VBootLiveReportM611 report;
    unsigned suffix_used;
    enum Route route;
    T64VLiveErrorM715 error;
#ifdef T64V_BACKGROUND_SCHED_M899
    const T64VBackgroundPrepM898 *background_prep;
    uint64_t prep_session_generation;
#endif
};
typedef T64VLiveWorkspaceM673 Stage;
static int poll(void *ctx,const uint8_t current[64],uint8_t next[64])
{
    Stage *n=ctx;
    if(n->suffix_used!=1)return -1;
    return t64v_session_input_m549(&n->clock,current,n->raw,next);
}
static int live_dispatch_pc(uint32_t pc)
{
    return pc==0x80015104U||pc==0x80015150U||pc==0x800151b0U||
           pc==0x800153f4U||pc==0x80015428U||pc==0x80015130U||
           pc==0x800154ecU||pc==0x80015510U||
           pc==0x80015528U||pc==0x8001fa70U||pc==0x8001fd18U;
}
/* Physical board identity survives cancellation and is independent of the
 * next join mask while the players are still choosing their settings. */
static int physical_roster_min(const T64VMultiFrameM505 *f,unsigned *mask,unsigned minimum)
{
    *mask=0;
    unsigned count=0;
    for(unsigned i=0;i<4;i++){
        const uint8_t *b=f->slot.boards[i];
        uint32_t addr=f->entry.parent.source_player_addresses[i];
        if(b[0x314]>1||t64v_read_be16(b+0x312)!=(int)i||
           addr<0x80000000U||addr>0x80800000U-T64V_MARKED_ROWS_BOARD_BYTES||(addr&3U))return 0;
        for(unsigned j=0;j<i;j++){
            uint32_t prev=f->entry.parent.source_player_addresses[j];
            if(addr<prev+T64V_MARKED_ROWS_BOARD_BYTES&&prev<addr+T64V_MARKED_ROWS_BOARD_BYTES)return 0;
        }
        *mask|=(unsigned)b[0x314]<<i;count+=b[0x314];
    }
    return count>=minimum&&count==(unsigned)t64v_read_be16(f->setup.scene+4)&&
        f->slot.active_ordinal==count&&f->slot.index==4U&&f->slot.stop_pc==0x80012db4U;
}
static int physical_roster(const T64VMultiFrameM505 *f,unsigned *mask)
{
    return physical_roster_min(f,mask,2);
}
static int joined_dispatch(const T64VMultiFrameM505 *f,uint32_t pc)
{
    T64VOriginalSceneInputAggregate ag;
    /* The Bio dispatch records the joined physical mask in its token. */
    const uint8_t *scene=f->setup.scene;
    const uint32_t token=t64v_read_be16(scene+20)==9?(uint16_t)t64v_read_be16(scene+64):0U;
    return f->worker.stop_pc==pc&&f->entry.source_stop_pc==pc&&
        f->entry.source_handler_caller_ra==0x80020570U&&f->worker.dispatch_token==token&&
        !memcmp(f->entry.parent.source_scene_be64,f->setup.scene,64)&&
        !memcmp(f->entry.parent.controller.controller_input64,f->setup.input,64)&&
        !t64v_original_scene_input_aggregate(f->setup.input,&ag)&&
        ag.flags_or==f->worker.flags_or&&ag.counters_sum==f->worker.counters_sum;
}
static int coherent_controllers(const T64VMultiFrameM505 *f)
{
    const T64VOriginalUpdateControllerCopy *saved=&f->entry.parent.controller;
    for(unsigned i=0;i<4;i++){
        const uint8_t *b=f->slot.boards[i];
        if(b[0x314]!=saved->player_status4[i]||memcmp(b+0x320,saved->player_words_be4[i],4))return 0;
    }
    T64VOriginalUpdateControllerCopy decoded=*saved;
    if(t64v_original_scene_update_controller_copy(&decoded)||
       memcmp(decoded.player_words_be4,saved->player_words_be4,sizeof(decoded.player_words_be4))||
       decoded.source_return_v1!=saved->source_return_v1||
       decoded.source_return_v1!=f->entry.parent.source_after_jal_register_a0)return 0;
    return 1;
}
/* Check the decoded cold multiplayer scene, physical boards and controller latch. */
static int join_frame(const T64VMultiFrameM505 *f,unsigned selector,enum Route route)
{
    const uint8_t *s=f->setup.scene;
    unsigned count=(uint16_t)t64v_read_be16(s+4),mask=(uint16_t)t64v_read_be16(s+64),boards;
    uint32_t pc=selector==2U?0x80015150U:0x800151b0U;
    int sub=t64v_read_be16(s+70);
    if(route==JOIN_PAUSE){
        if(!t64v_board_multi_pause_scene(s))return 0;
    }else if(sub!=(int)(selector==2U))return 0;
    const int setup_phase=t64v_join_setup_phase(s),play_phase=setup_phase-1;
    if(!t64v_join_choice_selected(s)||count<2U||count>4U||(play_phase==9&&count!=2U)||
       mask>15U||t64v_read_be16(s+6)!=1||
       t64v_read_be16(s+18)!=play_phase||t64v_read_be16(s+20)!=play_phase||
       t64v_read_be16(s+22)!=play_phase||t64v_read_be16(s+24)!=play_phase||
       t64v_read_be16(s+26)!=setup_phase||
       t64v_read_be16(s+28)!=(int)selector||t64v_read_be16(s+30)!=(int)selector||
       t64v_read_be16(s+42)!=1||t64v_read_be16(s+44)!=1||
       (route==JOIN_WAIT?t64v_read_be16(s+66)!=0:!t64v_board_normal_survivors(s))||
       t64v_read_be16(s+68)!=sub||
       f->entry.parent.source_selected_pc!=pc||!joined_dispatch(f,pc)||
       !physical_roster(f,&boards)||boards!=mask)return 0;
    return coherent_controllers(f);
}
/* During menu navigation, the retained boards still describe the previous
 * game. The cartridge updates the next roster independently. */
static int outer_frame(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    uint32_t pc=f->worker.stop_pc;
    unsigned old_mask;
    if(!physical_roster(f,&old_mask)||((uint16_t)t64v_read_be16(s+66)&~old_mask)||
       !joined_dispatch(f,pc))return 0;
    if(pc==0x80015104U)
        return f->entry.parent.source_selected_pc==pc&&t64v_board_single_start_scene(s,1);
    if(!t64v_board_outer_history(s,f->entry.parent.source_selected_pc))return 0;
    if(pc==0x8001fa70U)return t64v_board_main_mode_scene_m564(s);
    return pc==0x8001fd18U&&t64v_board_postmatch_setup_scene(s)&&
        (uint16_t)t64v_read_be16(s+64)<=15U;
}

/* At an outer setup dispatch the boards still belong to the old match.
 * The scene join mask already describes the next match. Count and validate
 * the two independently until selector zero rebuilds the boards. */
static int rejoin_frame(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    uint32_t pc=f->worker.stop_pc;
    if(pc==0x800151b0U){
        if(!join_frame(f,3,JOIN_PAUSE))return 0;
        int owner=t64v_read_be16(s+70);
        return owner&&s[0x149]==1&&(t64v_read_be16(f->slot.boards[owner-1]+0x322)&0x9000);
    }
    if(pc==0x80015104U){
        if(!t64v_board_join_start_scene(s,1)||f->entry.parent.source_selected_pc!=pc)return 0;
    }else if(pc==0x8001fd18U){
        if(!t64v_board_postmatch_setup_scene(s)||f->entry.parent.source_selected_pc!=0x800151b0U||
           !t64v_join_setup_selected(s)||t64v_read_be16(s+22)!=t64v_join_setup_phase(s)||
           t64v_read_be16(s+28)!=3||(uint16_t)t64v_read_be16(s+42)>1U||
           t64v_read_be16(s+44)!=1||(uint16_t)t64v_read_be16(s+64)>15U)return 0;
    }else return 0;
    unsigned old_mask;
    return physical_roster(f,&old_mask)&&!((uint16_t)t64v_read_be16(s+66)&~old_mask)&&joined_dispatch(f,pc);
}

/* Result boards keep their physical ports even after their loss flags are set. */
static int result_context(const T64VMultiFrameM505 *f,uint32_t pc)
{
    const uint8_t *s=f->setup.scene;
    unsigned mask,dead=0;
    if(!physical_roster(f,&mask)||mask!=(uint16_t)t64v_read_be16(s+64))return 0;
    for(unsigned i=0;i<4;i++)
        if((mask&(1U<<i))&&f->slot.boards[i][0x32a])dead|=1U<<i;
    const int setup_phase=t64v_join_setup_phase(s),play_phase=setup_phase-1;
    return t64v_join_choice_selected(s)&&(play_phase!=9||t64v_read_be16(s+4)==2)&&
        dead==(uint16_t)t64v_read_be16(s+66)&&t64v_read_be16(s+6)==1&&
        t64v_read_be16(s+18)==play_phase&&t64v_read_be16(s+20)==play_phase&&
        t64v_read_be16(s+22)==play_phase&&t64v_read_be16(s+26)==setup_phase&&
        t64v_read_be16(s+42)==1&&t64v_read_be16(s+44)==1&&!t64v_read_be16(s+68)&&
        f->entry.parent.source_selected_pc==pc&&joined_dispatch(f,pc)&&coherent_controllers(f);
}
static int round_frame(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    uint32_t pc=f->worker.stop_pc;
    if(pc==0x800151b0U)return join_frame(f,3,JOIN_ACTIVE);
    if(pc==0x800153f4U){
        if(!t64v_board_result_sweep_scene(s))return 0;
    }else if(pc!=0x800154a4U||!t64v_board_round_scene(s,pc,-1))return 0;
    return result_context(f,pc);
}
/* M740 starts only at the post-countdown decision or the selected restart.
 * Final menu is an output boundary; a later adapter must handle its body. */
static int decision_frame(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    uint32_t pc=f->worker.stop_pc;
    if(!result_context(f,pc)||!t64v_board_result_shape(s))return 0;
    int max=0,first=4;
    for(unsigned i=0;i<4;i++)if(f->slot.boards[i][0x314]){
        int wins=t64v_read_be16(f->slot.boards[i]+0x2fe);
        if(wins<0||wins>3||t64v_read_be16(f->slot.boards[i]+0x324))return 0;
        if(wins>max)max=wins;
        if(wins==3&&first==4)first=(int)i;
    }
    if(!max||t64v_read_be16(s+62)!=first)return 0;
    switch(pc){
    case 0x800154a4U:return t64v_board_round_scene(s,pc,-1);
    case 0x800154d4U:return max==3&&t64v_board_round_scene(s,pc,-1);
    case 0x80015130U:return max<3&&t64v_board_restart_scene(s,-1)&&t64v_read_be16(s+8)==238;
    case 0x80015510U:return max==3&&t64v_board_final_menu_scene(s)&&t64v_read_be16(s+8)==237&&!s[0x149];
    default:return 0;
    }
}
/* A completed match's menu may transfer its cursor owner to another
 * participant. The original third-win owner is no longer immutable. */
static int match_menu_frame(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    uint32_t pc=f->worker.stop_pc;
    if(pc==0x80015104U&&t64v_board_join_start_scene(s,1))return rejoin_frame(f);
    if(pc==0x8001fd18U){
        unsigned old_mask;
        const int phase=t64v_join_setup_phase(s);
        if(!phase)return 0;
        int stage=t64v_read_be16(s+44),choice=t64v_read_be16(s+46+phase-6),last=t64v_read_be16(s+42);
        return t64v_board_postmatch_setup_scene(s)&&f->entry.parent.source_selected_pc==0x80015510U&&
            t64v_read_be16(s+20)==phase&&t64v_read_be16(s+22)==phase&&t64v_read_be16(s+28)==10&&
            stage>=0&&stage<=1&&last>=0&&last<=1&&choice>=0&&choice<=1&&(!stage||choice==1)&&
            (uint16_t)t64v_read_be16(s+64)<=15U&&physical_roster(f,&old_mask)&&
            !((uint16_t)t64v_read_be16(s+66)&~old_mask)&&joined_dispatch(f,pc);
    }
    if(!result_context(f,pc)||!t64v_board_result_shape(s))return 0;
    unsigned mask=(uint16_t)t64v_read_be16(s+64),owner=(uint16_t)t64v_read_be16(s+62);
    if(owner>=4U||!(mask&(1U<<owner)))return 0;
    int max=0;
    for(unsigned i=0;i<4;i++)if(f->slot.boards[i][0x314]){
        int wins=t64v_read_be16(f->slot.boards[i]+0x2fe);
        if(wins<0||wins>3||t64v_read_be16(f->slot.boards[i]+0x324))return 0;
        if(wins>max)max=wins;
    }
    if(max!=3)return 0;
    if(pc==0x80015510U)return t64v_board_final_menu_scene(s);
    return pc==0x80015104U&&!t64v_read_be16(s+28)&&!t64v_read_be16(s+30)&&!s[0x149];
}
/* One old board remains allocated through the new join menu. This
 * route is only selected by the semantic TV owner, never the ordinary
 * single-player or exact multiplayer entry points. */
static int switch_frame(const T64VMultiFrameM505 *f)
{
    const uint8_t *s=f->setup.scene;
    uint32_t pc=f->worker.stop_pc;
    unsigned old_mask;
    if(t64v_read_be16(s+4)!=1||!physical_roster_min(f,&old_mask,1)||!joined_dispatch(f,pc))return 0;
    /* After a solo loss, the results screen leaves the old board marked
     * eliminated until selector zero creates the new boards. Validate that
     * history against the retained physical slot, never the new join mask. */
    unsigned eliminated=(uint16_t)t64v_read_be16(s+66),dead=0;
    for(unsigned i=0;i<4;i++)
        if((old_mask&(1U<<i))&&f->slot.boards[i][0x32a])dead|=1U<<i;
    if(eliminated!=dead)return 0;
    if(eliminated){
        int result=t64v_read_be16(s+32);
        if((result!=9&&result!=10)||s[0x149]!=1)return 0;
        if(pc==0x8001fd18U&&(f->entry.parent.source_selected_pc!=0x80015528U||
           t64v_read_be16(s+28)!=11||t64v_read_be16(s+30)!=11))return 0;
    }
    if(pc==0x80015104U)
        return f->entry.parent.source_selected_pc==pc&&t64v_board_join_start_scene(s,1);
    return pc==0x8001fd18U&&t64v_board_postmatch_setup_scene(s)&&
        t64v_board_outer_history(s,f->entry.parent.source_selected_pc)&&
        t64v_join_setup_selected(s)&&t64v_read_be16(s+22)==t64v_join_setup_phase(s)&&
        (uint16_t)t64v_read_be16(s+44)<=1U&&
        (uint16_t)t64v_read_be16(s+64)<=15U;
}
static int multiplayer_frame(const T64VMultiFrameM505 *f,unsigned selector,enum Route route)
{
    if(route==JOIN_SWITCH)return switch_frame(f);
    if(route==JOIN_OUTER)return outer_frame(f);
    if((route==JOIN_RESTART||route==JOIN_FINAL)&&f->worker.stop_pc==0x8001fd18U&&
       !t64v_read_be16(f->setup.scene+44))return outer_frame(f);
    if(route==JOIN_RESTART)return rejoin_frame(f);
    if(route==JOIN_ROUND)return round_frame(f);
    if(route==JOIN_DECISION)return decision_frame(f);
    if(route==JOIN_FINAL)return match_menu_frame(f);
    return join_frame(f,selector,route);
}

static int join_wait_audio(const T64VRoundAudioM510 *a)
{
    uint32_t object=a->resource.object_address;
    return a->resource.selected_index<14U&&object>=0x80000000U&&
        object<=0x80800000U-84U&&!(object&3U)&&a->queue.owner==object+72U&&
        a->queue.mi_mask<=63U&&a->queue.node_count<=T64V_M489_NODES;
}
static int suffix(void *ctx,const uint8_t scene[360],uint32_t *seed,uint32_t *resource)
{
    Stage *n=ctx;
    const T64VBootServiceM596 *s=n->original;
    int phase=t64v_read_be16(scene+20),sub=t64v_read_be16(scene+70);
    int next=t64v_read_be16(scene+22);
    int gameplay=phase==5||phase==7||phase==9;
    int setup=phase==6||phase==8||phase==10;
    int mode=phase==4;
    if(n->suffix_used++||sub<0||sub>4||(!gameplay&&!setup&&!mode))return -1;
    if(gameplay&&next!=phase&&!(next==phase+1&&!sub&&
        (t64v_read_be16(scene+44)==1||t64v_board_single_exit_tail(scene,1)||
         (n->route==JOIN_FINAL&&t64v_board_final_confirm_scene(scene,1)))))return -1;
    if(setup&&next!=phase&&!(next==4&&t64v_board_postmatch_setup_scene(scene))&&!t64v_board_single_start_scene(scene,0)&&
       !((n->route==JOIN_RESTART||n->route==JOIN_FINAL||n->route==JOIN_SWITCH)&&t64v_board_join_start_scene(scene,0)))return -1;
    if(mode&&!t64v_board_main_mode_scene_m564(scene))return -1;
    /* Prompt uses sub=1, while selector3 pause uses a 1-based player
       slot (1..4). The actual source suppresses EMPTY for either. */
    if(sub&&t64v_read_be16(scene+28)==3){
        if(n->route==JOIN_PAUSE?!t64v_board_multi_pause_scene(scene):!t64v_board_pause_scene(scene))return -1;
    }else if(sub>1)return -1;
    T64VBootWorkerM580 w={0};
    w.output_pending=!!n->queued;w.auxiliary_busy=s->render.transition.gate.busy;
    w.globals.resource=*resource;w.globals.seed=*seed;
    if(!sub){
        n->report.empty_calls=1;
        /* M594 validates selector before its idle/pending early return. */
        if(s->render.selector>1)return -1;
        if(!w.output_pending&&w.auxiliary_busy&&s->render.transition.gate.counter<64){
            int rc = t64v_boot_render_prepare_step_m860(&w, &s->render, &n->render.step);
            if (rc < 0) return rc;
            if (!rc) {
                n->render_change = RENDER_STEP;
                w.auxiliary_busy = n->render.step.gate.busy;
                n->report.visual_steps = 1;
            }
        }
    }
    unsigned previously_pending=w.output_pending;
    if(!w.output_pending&&!w.auxiliary_busy&&w.globals.resource){
        n->queued=w.globals.resource;w.output_pending=1;n->report.submissions=1;
    }
    if(n->delivery.complete){
        if(n->delivery.complete!=1||!previously_pending||!n->queued||
           n->queued!=w.globals.resource||w.auxiliary_busy)return -1;
        int rc;
#ifdef T64V_BACKGROUND_SCHED_M899
        if(n->route==SINGLE && n->background_prep)
            rc=t64v_boot_render_prepare_cached_game_m898(n->rom,&w,&s->render,
                n->delivery.payload,n->delivery.scratch,&n->render.delivery,
                n->background_prep,1,n->prep_session_generation);
        else
#endif
            rc=t64v_boot_render_prepare_game_m861(n->rom, &w, &s->render,
                n->delivery.payload, n->delivery.scratch, &n->render.delivery);
        if (rc) return rc;
        n->render_change = RENDER_DELIVERY;
        n->queued = 0;
        n->report.deliveries = 1;
    }else if(n->delivery.payload||n->delivery.scratch)return -1;
    *seed=w.globals.seed;*resource=w.globals.resource;
    return 0;
}
T64VLiveWorkspaceM673 *t64v_live_workspace_create_m673(void)
{
    Stage *n=malloc(sizeof(*n));
    if(n){n->stats=(T64VLiveWorkspaceReportM673){0};n->error=(T64VLiveErrorM715){0};
#ifdef T64V_BACKGROUND_SCHED_M899
        n->background_prep=NULL;n->prep_session_generation=0;
#endif
    }
    return n;
}
#ifdef T64V_BACKGROUND_SCHED_M899
void t64v_live_workspace_bind_prep_m899(T64VLiveWorkspaceM673 *n,
    const T64VBackgroundPrepM898 *p,uint64_t generation)
{
    if(!n)return;
    n->background_prep=generation?p:NULL;
    n->prep_session_generation=p?generation:0;
}
int t64v_live_workspace_prep_bound_m899(const T64VLiveWorkspaceM673 *n)
{
    return n && n->background_prep && n->prep_session_generation;
}
#endif
T64VLiveErrorM715 t64v_live_workspace_error_m715(const T64VLiveWorkspaceM673 *n)
{
    return n?n->error:(T64VLiveErrorM715){0};
}
void t64v_live_workspace_destroy_m673(T64VLiveWorkspaceM673 *n){free(n);}
int t64v_live_workspace_report_m673(const T64VLiveWorkspaceM673 *n,T64VLiveWorkspaceReportM673 *out)
{
    const T64VBoardBuffer r[]={{n,sizeof(*n)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
    *out=n->stats;return 0;
}
static int tick(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out,Stage *workspace,enum Route route,
    const T64VMultiStackM505 *stack,T64VMultiFrameReportM505 *interaction_out)
{
    if(!rom||!session||!session->frame||!session->layout||!session->arena||
       !session->audio||!session->save)return -1;
    T64VMultiFrameM505 *f=session->frame;T64VBoardDisplayArenaM475 *a=session->arena;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {session,sizeof(*session)},{f,sizeof(*f)},{session->layout,sizeof(*session->layout)},
        {a,sizeof(*a)},{a->bytes,a->capacity},{session->audio,sizeof(*session->audio)},
        {session->save,sizeof(*session->save)},{svc,sizeof(*svc)},{delivery,sizeof(*delivery)},
        {clock,sizeof(*clock)},{raw,4*sizeof(*raw)},{out,sizeof(*out)},{workspace,workspace?sizeof(*workspace):0},
        {stack,route==JOIN_ACTIVE||(route==JOIN_ROUND&&f->worker.stop_pc==0x800151b0U)?sizeof(*stack):0},
        {interaction_out,route==JOIN_ACTIVE?sizeof(*interaction_out):0}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])))return -1;
    if(workspace)workspace->error=(T64VLiveErrorM715){0};
    unsigned selector=route==JOIN_WAIT?2U:3U;
    enum Route next_route=route;
    if((route==JOIN_RESTART||route==JOIN_SWITCH)&&f->worker.stop_pc==0x80015104U){next_route=JOIN_WAIT;selector=2U;}
    if(route==JOIN_DECISION){
        uint32_t pc=f->worker.stop_pc;
        if(pc!=0x800154a4U&&pc!=0x800154d4U&&pc!=0x80015130U)return -1;
        if(pc==0x80015130U){next_route=JOIN_WAIT;selector=2U;}
    }
    if(route==JOIN_FINAL){
        uint32_t pc=f->worker.stop_pc;
        if(pc!=0x80015510U&&pc!=0x80015104U&&pc!=0x8001fd18U)return -1;
        if(pc==0x80015104U){next_route=JOIN_WAIT;selector=2U;}
    }
    int pause_requested=t64v_read_be16(f->setup.scene+70)||(f->entry.parent.source_after_jal_register_a0&0x1000U);
    if(route==JOIN_ROUND&&
       ((f->worker.stop_pc!=0x800151b0U&&f->worker.stop_pc!=0x800153f4U)||
        (f->worker.stop_pc==0x800151b0U?pause_requested:stack!=NULL)))return -1;
    if(a->capacity<8||a->capacity>0x700||
       clock->initialized>1||f->audio.disabled!=1||session->audio->loader.disabled!=1||
       session->audio->resource.phase||
       (route!=SINGLE?(clock->initialized!=1||!multiplayer_frame(f,selector,route)||
            !join_wait_audio(session->audio)||(route==JOIN_ACTIVE&&pause_requested)||(route==JOIN_PAUSE&&!pause_requested)):
        (t64v_read_be16(f->setup.scene+4)!=1||!live_dispatch_pc(f->worker.stop_pc)||
         (f->worker.stop_pc==0x800151b0U&&pause_requested&&!t64v_board_pause_scene(f->setup.scene))))){if(workspace)workspace->error=(T64VLiveErrorM715){16,-1};return -1;}
    Stage *n=workspace?workspace:t64v_live_workspace_create_m673();if(!n)return T64V_ROM_ERR_MEMORY;
    if(n->stats.ticks==UINT32_MAX){if(!workspace)free(n);return -1;}
    n->error=(T64VLiveErrorM715){0};
    n->render_change = RENDER_IDLE;
    n->suffix_used=0;n->route=route;n->report=(T64VBootLiveReportM611){0};
    n->original=svc;n->queued=svc->queued_resource;
    n->rom=rom;n->frame=*f;n->audio=*session->audio;n->layout=*session->layout;
    n->arena=*a;memcpy(n->backing,a->bytes,a->capacity);n->arena.bytes=n->backing;
    n->save=*session->save;n->delivery=*delivery;n->clock=*clock;
    memcpy(n->raw,raw,sizeof(n->raw));
    T64VSingleSessionM546 staged={&n->frame,&n->layout,&n->arena,&n->audio,&n->save};
    T64VPadFeedM551 feed={.poll=poll,.context=n,.suffix=suffix,.disposable_frame=workspace!=NULL,.ready_stage=&n->error.stage};
    uint8_t placeholder[64]={0};
    T64VMainModeGatesM565 gates={!!n->queued,svc->render.transition.gate.busy,svc->render.transition.gate.counter};
    int rc;
    T64VMultiFrameReportM505 interaction;
    if(route==JOIN_ACTIVE){
        rc=t64v_rom_multi_frame_feed_m736(rom,&n->layout,stack,placeholder,&n->frame,&interaction,&feed);
        if(!rc)n->report.tick=(T64VSingleTickM546){0x800151b0U,n->frame.worker.stop_pc,interaction.filtered_event,interaction.interaction.branch};
    }else if(route==JOIN_ROUND){
        uint32_t pc=f->worker.stop_pc;
        if(pc==0x800151b0U){
            rc=t64v_rom_multi_play_feed_m739(rom,&n->layout,stack,placeholder,&n->frame,&interaction,
                &n->audio.resource,&feed);
            if(!rc){
                uint32_t target=interaction.interaction.branch==2?0x800153f4U:pc;
                n->report.tick=(T64VSingleTickM546){pc,target,interaction.filtered_event,interaction.interaction.branch};
            }
        }else{
            T64VResultCountdownM507 result;
            rc=t64v_rom_multi_result_feed_m739(rom,&n->layout,placeholder,&n->frame,&result,&feed);
            if(!rc)n->report.tick=(T64VSingleTickM546){pc,result.next_pc,result.filtered_event,result.sweep.branch};
        }
    }else if(route==JOIN_DECISION){
        uint32_t pc=f->worker.stop_pc;
        if(pc==0x80015130U){
            T64VRoundRestartM509 result;
            rc=t64v_rom_round_restart_feed_m740(rom,&n->layout,placeholder,&n->frame,&result,&feed);
            if(!rc)n->report.tick=(T64VSingleTickM546){pc,result.next_pc,result.filtered_event,0};
        }else{
            T64VResultCountdownM507 result;
            rc=t64v_rom_round_decision_feed_m740(rom,&n->layout,placeholder,&n->frame,&result,&feed);
            if(!rc)n->report.tick=(T64VSingleTickM546){pc,result.next_pc,result.filtered_event,result.sweep.branch};
        }
        /* No decision or reset may silently alter wins or roster. */
        if(!rc){
            if(t64v_read_be16(f->setup.scene+64)!=t64v_read_be16(n->frame.setup.scene+64))rc=-1;
            for(unsigned i=0;i<4;i++)
                if(memcmp(f->slot.boards[i]+0x2fe,n->frame.slot.boards[i]+0x2fe,2))rc=-1;
        }
    }else if(route==JOIN_FINAL){
        uint32_t pc=f->worker.stop_pc;
        rc=t64v_rom_match_menu_feed_m741(rom,placeholder,&staged,&n->report.tick,&feed);
        if(!rc&&pc==0x80015104U){
            for(unsigned i=0;i<4;i++)if(n->frame.slot.boards[i][0x314]&&
                t64v_read_be16(n->frame.slot.boards[i]+0x2fe))rc=-1;
        }else if(!rc&&pc==0x80015510U){
            for(unsigned i=0;i<4;i++)if(memcmp(f->slot.boards[i]+0x2fe,n->frame.slot.boards[i]+0x2fe,2))rc=-1;
            unsigned branch=n->report.tick.branch;
            uint32_t target=n->report.tick.next_pc;
            if((branch==1&&target!=pc)||(branch==2&&target!=0x80015104U)||
               (branch==3&&target!=0x8001fd18U)||branch<1||branch>3||
               (branch==3?(t64v_read_be16(n->frame.setup.scene+64)||t64v_read_be16(n->frame.setup.scene+62)):
                 t64v_read_be16(f->setup.scene+64)!=t64v_read_be16(n->frame.setup.scene+64)))rc=-1;
        }
    }else if((route==JOIN_OUTER||route==JOIN_SWITCH)&&f->worker.stop_pc==0x8001fd18U&&!t64v_read_be16(f->setup.scene+44)){
        T64VOuterSetupM513 q;
        rc=t64v_rom_outer_frame_feed_m551(rom,placeholder,&n->frame,&q,0,&feed);
        if(!rc)n->report.tick=(T64VSingleTickM546){f->worker.stop_pc,q.next_pc,q.filtered_event,q.action};
    }else if(route==JOIN_PAUSE){
        rc=t64v_rom_session_pause_feed_m737(rom,placeholder,&n->frame,&n->audio,&n->report.tick,1,0,&feed);
    }else if(route==JOIN_RESTART||route==JOIN_SWITCH){
        if(f->worker.stop_pc==0x800151b0U){
            rc=t64v_rom_session_pause_feed_m737(rom,placeholder,&n->frame,&n->audio,&n->report.tick,1,1,&feed);
            if(!rc&&(n->report.tick.branch!=4||n->report.tick.next_pc!=0x8001fd18U||
               t64v_read_be16(n->frame.setup.scene+64)||t64v_read_be16(n->frame.setup.scene+62)))rc=-1;
        }else rc=t64v_rom_rejoin_feed_m738(rom,placeholder,&staged,&n->report.tick,&feed);
    }else if(route==JOIN_WAIT){
        selector=(f->entry.parent.source_after_jal_register_a0&0x9000U)?3U:2U;
        T64VRoundConfirmM510 report;
        rc=t64v_rom_round_start_feed_m551(rom,&n->layout,placeholder,&n->frame,&n->audio,&report,&feed);
        if(!rc)n->report.tick=(T64VSingleTickM546){0x80015150U,report.next_pc,report.filtered_event,0};
    }else rc=t64v_rom_session_feed_m565(rom,placeholder,&staged,&gates,&n->report.tick,&feed);
    /* A B/Up action can leave the opt-in join menu without creating a
     * game. Resume the ordinary one-player outer owner in that case. */
    if(!rc&&route==JOIN_SWITCH&&next_route==JOIN_SWITCH&&!switch_frame(&n->frame)){
        const uint8_t *s=n->frame.setup.scene;
        if(t64v_read_be16(s+4)==1&&!t64v_read_be16(s+44)&&
           t64v_board_outer_history(s,n->frame.entry.parent.source_selected_pc)&&
           ((n->frame.worker.stop_pc==0x8001fa70U&&t64v_board_main_mode_scene_m564(s))||
            (n->frame.worker.stop_pc==0x8001fd18U&&t64v_board_postmatch_setup_scene(s)&&!t64v_join_choice_selected(s))))
            next_route=SINGLE;
    }
    /* Selector zero recounts a newly selected one-player roster. */
    if(!rc&&route==JOIN_OUTER&&f->worker.stop_pc==0x80015104U&&
       t64v_read_be16(n->frame.setup.scene+4)==1&&n->frame.worker.stop_pc==0x80015150U)
        next_route=SINGLE;
    if(!rc&&(feed.used!=1||n->suffix_used!=1||
        (next_route!=SINGLE?(!multiplayer_frame(&n->frame,selector,next_route)||!join_wait_audio(&n->audio)||
               n->frame.audio.disabled!=1||n->audio.loader.disabled!=1||n->audio.resource.phase||
               n->report.tick.next_pc!=n->frame.worker.stop_pc):
              !live_dispatch_pc(n->frame.worker.stop_pc)))){n->error.stage=17;rc=-1;}
    if(rc)n->error.code=rc;else n->error=(T64VLiveErrorM715){0};
    if(!rc){*f=n->frame;*session->audio=n->audio;*session->layout=n->layout;
        memcpy(a->bytes,n->backing,a->capacity);a->cursor=n->arena.cursor;
        *session->save=n->save;
        if (n->render_change == RENDER_STEP)
            t64v_boot_render_commit_step_m860(&svc->render, &n->render.step, &svc->display_guest);
        else if (n->render_change == RENDER_DELIVERY)
            t64v_boot_render_commit_delivery_m861(&svc->render, &n->render.delivery);
        svc->queued_resource = n->queued;
        if (n->render_change != RENDER_IDLE) n->stats.image_transactions++;
        else n->stats.image_skips++;
        n->stats.ticks++;*clock=n->clock;*out=n->report;
        if(route==JOIN_ACTIVE)*interaction_out=interaction;
    }
    if (n->render_change == RENDER_DELIVERY)
        free(n->render.delivery.image);
    if(!workspace)free(n);
    return rc;
}

int t64v_boot_live_tick_m611(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,SINGLE,NULL,NULL);
}
int t64v_boot_live_workspace_m673(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out,T64VLiveWorkspaceM673 *workspace)
{
    if(!workspace)return -1;
    return tick(rom,session,svc,delivery,clock,raw,out,workspace,SINGLE,NULL,NULL);
}

int t64v_boot_join_wait_tick_m735(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,JOIN_WAIT,NULL,NULL);
}

int t64v_boot_join_active_tick_m736(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,T64VSessionInputClockM549 *clock,
    const T64VRawPad raw[4],const T64VMultiStackM505 *stack,T64VBootLiveReportM611 *out,
    T64VMultiFrameReportM505 *interaction)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,JOIN_ACTIVE,stack,interaction);
}

int t64v_boot_join_pause_tick_m737(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,JOIN_PAUSE,NULL,NULL);
}

int t64v_boot_join_restart_tick_m738(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,JOIN_RESTART,NULL,NULL);
}

int t64v_boot_join_round_tick_m739(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,T64VSessionInputClockM549 *clock,
    const T64VRawPad raw[4],const T64VMultiStackM505 *stack,T64VBootLiveReportM611 *out)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,JOIN_ROUND,stack,NULL);
}

int t64v_boot_join_decision_tick_m740(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,JOIN_DECISION,NULL,NULL);
}

int t64v_boot_join_match_tick_m741(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],T64VBootLiveReportM611 *out)
{
    return tick(rom,session,svc,delivery,clock,raw,out,NULL,JOIN_FINAL,NULL,NULL);
}

/* Route by the committed controller latch. The fresh sample is consumed by
 * tick only after the current update succeeds. */
int t64v_boot_join_dispatch_m748(T64VRom *rom,const T64VSingleSessionM546 *session,
    T64VBootServiceM596 *svc,const T64VBootDeliveryM596 *delivery,T64VSessionInputClockM549 *clock,
    const T64VRawPad raw[4],const T64VMultiStackM505 *stack,T64VBootLiveReportM611 *out,
    T64VLiveWorkspaceM673 *workspace,int runtime)
{
    if(!session||!session->frame)return -1;
    const T64VMultiFrameM505 *f=session->frame;
    const uint8_t *s=f->setup.scene;
    uint32_t pc=f->worker.stop_pc;
    enum Route route;
    int active=0;
    if(runtime&&t64v_read_be16(s+4)==1&&
       (pc==0x8001fd18U||pc==0x80015104U))route=JOIN_SWITCH;
    else switch(pc){
    case 0x80015150U:route=JOIN_WAIT;break;
    case 0x800151b0U:{
        int pause=t64v_read_be16(s+70);
        if(pause<0||pause>4)return -1;
        if(pause||(f->entry.parent.source_after_jal_register_a0&0x1000U)){
            int cancel=pause&&s[0x149]==1&&
                (t64v_read_be16(f->slot.boards[pause-1]+0x322)&0x9000U);
            route=cancel?JOIN_RESTART:JOIN_PAUSE;
        }else{route=JOIN_ROUND;active=1;}
        break;
    }
    case 0x800153f4U:route=JOIN_ROUND;break;
    case 0x800154a4U:case 0x800154d4U:case 0x80015130U:
        route=JOIN_DECISION;break;
    case 0x80015510U:route=JOIN_FINAL;break;
    case 0x80015104U:
        if(t64v_board_single_start_scene(s,1))route=JOIN_OUTER;
        else route=t64v_board_join_start_scene(s,1)?JOIN_RESTART:JOIN_FINAL;
        break;
    case 0x8001fa70U:route=JOIN_OUTER;break;
    case 0x8001fd18U:
        if(!t64v_read_be16(s+44)||(t64v_read_be16(s+40)>=0&&t64v_read_be16(s+40)<=2&&
            !t64v_read_be16(s+46+2*t64v_read_be16(s+40))))route=JOIN_OUTER;
        else if(f->entry.parent.source_selected_pc==0x800151b0U)route=JOIN_RESTART;
        else if(f->entry.parent.source_selected_pc==0x80015510U)route=JOIN_FINAL;
        else return -1;
        break;
    default:return -1;
    }
    /* At M504, every transfer path defines T4 before it is tested, and
     * a successful transfer defines A0 and V1 before storing a target.
     * The target-cycle path defines T4 from the current board and A0
     * from each candidate. Other paths only retain scratch diagnostics.
     * M745 chooses a representative of those dead incoming values; this
     * is NOT a reconstruction of original guest stack bytes.
     * The disabled audio queue already has owned message storage from
     * cold initialization. Only type/gain halfwords have meaning in
     * this silent path. No guest message padding is imported here. */
    const T64VMultiStackM505 dead_inputs={0,0};
    if(runtime&&active)stack=&dead_inputs;
    if(!!stack!=active)return -1;
    return tick(rom,session,svc,delivery,clock,raw,out,workspace,route,stack,NULL);
}
