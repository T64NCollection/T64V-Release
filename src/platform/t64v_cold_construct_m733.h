#ifndef T64V_COLD_CONSTRUCT_M733_H
#define T64V_COLD_CONSTRUCT_M733_H
#include "t64v_cold_session_m613.h"
/* Isolated cold multiplayer construction result. The owner stops at the
 * original selector-two wait, before confirmation or active gameplay.
 * It is not yet supported by the ordinary single-player live owner API. */
typedef struct {
    T64VColdSessionM613 owner;
    T64VColdReportM613 steps[3];
} T64VColdConstructM733;
/* Three explicitly supplied raw[4] samples in contiguous order: all-ready
 * join update, construction poll, and next-worker poll after delivery.
 * The delivery must match the actual queued construction resource and
 * owner destinations. No input, delivery, previous match or seed is made
 * up. This does not change the ordinary owner's all-ready refusal.
 * The existing silent cold audio path requires disabled audio and phase0.
 * Input objects are read-only; the complete output commits only on success.
 * ROM read counters/cache side effects are outside this transaction. */
int t64v_cold_construct_m733(T64VRom *,const T64VColdSessionM613 *,
    const T64VRawPad raw12[12],const T64VBootDeliveryM596 *,T64VColdConstructM733 *);
/* Opt-in owner: one real raw sample and one worker boundary per call.
 * The existing ordinary owner API is unchanged. A published image waits
 * for actual delivery (return 1 unchanged); live multiplayer routes use
 * the prior latched dispatch. Supply the actual two saved parent words
 * only for a nonpaused active body, NULL elsewhere. Persistent stack
 * ownership and physical launcher activation are separate work. */
int t64v_cold_join_tick_m744(T64VRom *,T64VColdSessionM613 *,const T64VRawPad [4],
    const T64VBootDeliveryM596 *,const T64VMultiStackM505 *,T64VColdReportM613 *);
/* Runtime-facing silent route. Like M744, one raw sample per successful
 * update, return 1 unchanged while awaiting delivery. Unlike M744, no
 * caller stack words: the M504 incoming A0/T4 values are dead for all
 * semantic outputs, and only scratch diagnostics could distinguish them.
 * Owned silent gain messages preserve their backing, not guest padding.
 * The exact M744 API remains available for byte-level oracle comparisons.
 * Does not enable playback, hardware input or presentation. */
int t64v_cold_join_runtime_tick_m745(T64VRom *,T64VColdSessionM613 *,
    const T64VRawPad [4],const T64VBootDeliveryM596 *,T64VColdReportM613 *);
/* Runtime update using the launcher's existing live workspace, when supplied.
 * The workspace is caller-owned and reusable after a rejected update. */
int t64v_cold_join_runtime_workspace_m748(T64VRom *,T64VColdSessionM613 *,
    const T64VRawPad [4],const T64VBootDeliveryM596 *,T64VColdReportM613 *,T64VLiveWorkspaceM673 *);
#endif
