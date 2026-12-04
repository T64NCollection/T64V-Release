#ifndef T64V_BOOT_GAME_M609_H
#define T64V_BOOT_GAME_M609_H
#include "t64v_boot_publish_m607.h"
/* Post-dispatch worker suffix: supplemental=1 skips EMPTY. Admit
 * a resource submission only when the actual pending/busy gates clear.
 * Queue identity is retained until explicit delivery. */
int t64v_boot_game_submit_m609(const T64VMultiFrameM505 *,T64VBootServiceM596 *);
/* Original render worker acknowledgement after successful image load.
 * Carries shared RNG and resource handle back into gameplay state. */
int t64v_boot_game_deliver_m609(T64VRom *,T64VMultiFrameM505 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *);
/* Fresh input + next original dispatcher. This bounded handoff assumes
 * the first queued resource has been delivered, NOT that its visual
 * transition has completed. Busy remains in the persistent service.
 * No EMPTY call while supplemental current is nonzero. */
int t64v_boot_game_next_m609(T64VRom *,T64VMultiFrameM505 *,
    const T64VBoardStartProducerM482 *,const T64VBootServiceM596 *,
    T64VSessionInputClockM549 *,const T64VRawPad [4]);
/* Isolated cold ordinary multiplayer counterpart. Require the real
 * case-zero publication with 2..4 participants, matching scene count,
 * physical board identities/status and fresh setup history. The one-player
 * APIs above retain their original guards. No confirmation or live tick.
 * Submit/deliver preserve queued-handle identity and use M608's real image
 * transaction. Next stops at selector two (15150) with busy unchanged. */
int t64v_boot_join_game_submit_m734(const T64VMultiFrameM505 *,T64VBootServiceM596 *);
int t64v_boot_join_game_deliver_m734(T64VRom *,T64VMultiFrameM505 *,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *);
int t64v_boot_join_game_next_m734(T64VRom *,T64VMultiFrameM505 *,
    const T64VBoardStartProducerM482 *,const T64VBootServiceM596 *,
    T64VSessionInputClockM549 *,const T64VRawPad [4]);
#endif
