#ifndef T64V_MULTI_FRAME_M505_H
#define T64V_MULTI_FRAME_M505_H
#include "t64v_multi_interaction_m504.h"
#include "t64v_score_sweep_m502.h"
#include "t64v_board_next_worker_m485.h"

/* Persistent state between original selector-3 gameplay updates. */
typedef struct {
    T64VOriginalSetupStateM468 setup;
    T64VOriginalUpdateHandlerEntry entry;
    T64VBoardCreateSlotM472 slot;
    T64VBoardCreateFinishM479 finish;
    T64VBoardStartAudioM481 audio;
    T64VOriginalSceneDispatchComposed graph;
    T64VBoardNextWorkerM485 worker;
} T64VMultiFrameM505;

typedef struct {
    uint32_t saved_a0, saved_t4; /* Big-endian guest words at UPDATE SP-28 and SP-24, decoded. */
} T64VMultiStackM505;

typedef struct {
    T64VMultiInteractionM504 interaction;
    T64VMultiScratchM504 stack_after_interaction;
    uint32_t filtered_event;
} T64VMultiFrameReportM505;

/* Resume M504's ordinary return at 15580 and run 14604 and the UPDATE
 * epilogue. finish holds the preceding global selection and RNG seed. */
int t64v_rom_multi_return_m505(T64VRom *rom, T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry, const T64VBoardCreateSlotM472 *slot,
    const T64VActiveSweepM496 *sweep, const T64VMultiInteractionM504 *interaction,
    T64VBoardCreateFinishM479 *finish);

/* One ordinary 2–4 player update through encoding, followed by the
 * next scheduled dispatch/decode and controller copy. Supply the live
 * two stack words for this activation and four fresh 16-byte pad slots.
 * The original worker materializes S1 itself. On a later unsupported
 * transition or read error no frame, scratch or report is published. */
int t64v_rom_multi_frame_m505(T64VRom *rom, const T64VBoardCreateLayoutM474 *layout,
    const T64VMultiStackM505 *stack, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VMultiFrameReportM505 *report);

#endif
