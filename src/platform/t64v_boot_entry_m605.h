#ifndef T64V_BOOT_ENTRY_M605_H
#define T64V_BOOT_ENTRY_M605_H
#include "t64v_boot_setup_m603.h"
#include "../../romloader/t64v_board_next_worker_m485.h"
/* First actual gameplay activation after cold ready confirmation.
 * Not a completed M505 frame: board loop has not run yet. All graph
 * addresses and encoded words retain the original startup allocation.
 * The unused 12 bytes beyond each 2292-byte transfer are native
 * padding (zero), not claimed as original heap contents. */
typedef struct {
    T64VOriginalSetupStateM468 setup;
    T64VOriginalUpdateHandlerEntry entry;
    T64VBoardCreateSlotM472 slot;
    T64VOriginalSceneDispatchComposed graph;
    T64VBoardNextWorkerM485 worker;
    T64VSessionInputClockM549 clock;
    T64VBoardCreatePrefixM471 prefix;
} T64VColdEntryM605;
/* Read-only cold state; one fresh poll, actual scene consumer/latch,
 * source phase5/7/9 handler and UPDATE case0 allocation/RNG prefix.
 * Stops at 12AE4 BEFORE physical board loop. Caller owns next-stage
 * layout/arena/save state and may publish this new owner only on success.
 * Worker event and outstanding background resources must be clear. */
int t64v_boot_entry_m605(T64VRom *,const T64VBootExchangeM585 *,
    const T64VOriginalSceneNodeGraphInit *,const T64VBootWorkerM580 *,
    const T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t worker_sp,
    const T64VBootModePaletteM601 *,T64VColdEntryM605 *);
/* Separate ordinary multiplayer first-match entry after the original
 * all-ready joining tail/producer. Requires phase6 -> phase5, stage1,
 * choice1, count0, and 2..4 genuinely ready physical participants.
 * Inactive option bytes are ignored; participant level/height are bounded.
 * Uses one fresh poll and the actual graph/handler/M471 prefix, preserving
 * caller cold state and output on failure. ROM read counters/cache side
 * effects are outside this transaction. Stops at 12AE4 with arena-reset flag1
 * before board creation. Does not enable the integrated M727 transition
 * or provide a complete frame. The original M605 one-player API remains
 * restricted to its existing stage3 ready contract. */
int t64v_boot_join_entry_m732(T64VRom *,const T64VBootExchangeM585 *,
    const T64VOriginalSceneNodeGraphInit *,const T64VBootWorkerM580 *,
    const T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t worker_sp,
    const T64VBootModePaletteM601 *,T64VColdEntryM605 *);
#endif
