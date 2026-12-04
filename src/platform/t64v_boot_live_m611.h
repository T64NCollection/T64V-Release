#ifndef T64V_BOOT_LIVE_M611_H
#define T64V_BOOT_LIVE_M611_H
#include "t64v_boot_start_m610.h"
#include "t64v_session_raw_m551.h"
/* Live cold-start successor: one start-prompt or ordinary active update,
 * original post-dispatch resource gates, explicit next POLL delivery and
 * one fresh pad sample. Silent audio only. Pause cancel can return a live frame
 * to single-player setup and continue through board creation.
 * All frame/audio/service/input/report state commits together. */
typedef struct {
    uint32_t empty_calls,visual_steps,submissions,deliveries;
    T64VSingleTickM546 tick;
} T64VBootLiveReportM611;
int t64v_boot_live_tick_m611(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,
    T64VSessionInputClockM549 *,const T64VRawPad [4],T64VBootLiveReportM611 *);
/* Explicit cold ordinary multiplayer prompt only. Requires a coherent
 * decoded selector2 frame with 2..4 participants and disabled audio;
 * executes M517 plus the original footer and following poll, stopping at
 * selector2 or the first selector3 dispatch before its body. A call that
 * starts active is rejected. All outputs commit atomically.
 * audio.queue.message retains the existing caller-owned 16-byte stack
 * backing, including live padding; confirmation writes only +0/+4
 * halfwords. No implicit reseeding, image delivery, or fade advancement. */
int t64v_boot_join_wait_tick_m735(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,
    T64VSessionInputClockM549 *,const T64VRawPad [4],T64VBootLiveReportM611 *);
/* One ordinary cold multiplayer update through the resource footer and next
 * raw poll. The caller supplies live stack words from this activation.
 * Both reports and all owner state publish only on a successful active return. */
int t64v_boot_join_active_tick_m736(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],const T64VMultiStackM505 *,T64VBootLiveReportM611 *,
    T64VMultiFrameReportM505 *);
/* A latched participating Start enters pause. The owning port can navigate
 * and resume. Gain messages use the caller's live stack backing in
 * audio.queue.message. Each successful call ends after the next raw poll. */
int t64v_boot_join_pause_tick_m737(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],T64VBootLiveReportM611 *);
/* Follow the pause owner's confirmed Game Cancel through multiplayer setup,
 * rejoining and creation. Each successful call publishes one worker poll.
 * The returned READY dispatch continues through the M735 wait entry. */
int t64v_boot_join_restart_tick_m738(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],T64VBootLiveReportM611 *);
/* One joined gameplay or result-countdown update. Active play supplies the
 * two caller stack words and discovers a round ending during its board sweep.
 * Countdown uses a NULL stack and stops at the following round decision. */
int t64v_boot_join_round_tick_m739(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],const T64VMultiStackM505 *,T64VBootLiveReportM611 *);
/* One post-countdown decision or ordinary round reset, followed by the
 * resource footer and raw poll. Stop at READY or the final menu dispatch. */
int t64v_boot_join_decision_tick_m740(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],T64VBootLiveReportM611 *);
/* One match-results menu update, YES rematch construction, or NO setup
 * and multiplayer rejoin update. Never expose a partially confirmed frame.
 * Other setup choices and the ordinary launcher remain separate. */
int t64v_boot_join_match_tick_m741(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],T64VBootLiveReportM611 *);
/* One private update workspace, reusable across ticks. No reentrancy;
 * caller owns allocation and closes it. Stats count successful updates,
 * full image-state transactions and skips, not elapsed time. */
typedef struct T64VLiveWorkspaceM673 T64VLiveWorkspaceM673;
typedef struct {uint32_t ticks,image_transactions,image_skips;} T64VLiveWorkspaceReportM673;
T64VLiveWorkspaceM673 *t64v_live_workspace_create_m673(void);
typedef struct {unsigned stage;int code;} T64VLiveErrorM715;
T64VLiveErrorM715 t64v_live_workspace_error_m715(const T64VLiveWorkspaceM673 *);
void t64v_live_workspace_destroy_m673(T64VLiveWorkspaceM673 *);
#ifdef T64V_BACKGROUND_SCHED_M899
#include "../../romloader/t64v_background_prep_m898.h"
/* Borrow only for the duration of one caller-controlled update. */
void t64v_live_workspace_bind_prep_m899(T64VLiveWorkspaceM673 *,
    const T64VBackgroundPrepM898 *, uint64_t session_generation);
int t64v_live_workspace_prep_bound_m899(const T64VLiveWorkspaceM673 *);
#endif
int t64v_live_workspace_report_m673(const T64VLiveWorkspaceM673 *,T64VLiveWorkspaceReportM673 *);
int t64v_boot_live_workspace_m673(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],T64VBootLiveReportM611 *,T64VLiveWorkspaceM673 *);
/* Joined-owner dispatch. A supplied workspace holds the private transaction;
 * raw input, image and owner state commit together. */
int t64v_boot_join_dispatch_m748(T64VRom *,const T64VSingleSessionM546 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VSessionInputClockM549 *,
    const T64VRawPad [4],const T64VMultiStackM505 *,T64VBootLiveReportM611 *,
    T64VLiveWorkspaceM673 *,int);
#endif
