#ifndef T64V_SCENE_SETUP_ACTIVE_M468_H
#define T64V_SCENE_SETUP_ACTIVE_M468_H
#include <stddef.h>
#include <stdint.h>
#include "scene_mode2_confirm_m466.h"
#include "scene_mode3_ready_m467.h"

/* Original F50C -> four F488 -> 48 F460 calls.
 * For each player's 12 triplets, first byte>=31 becomes30 and
 * second byte becomes5. Third byte and values0..30 are preserved.
 * Returns number of changed triplets0..48, -1 for invalid buffer.
 * The count is native diagnostic metadata; original F50C returns void. */
int t64v_original_setup_initialize_m468(uint8_t *scene,size_t bytes);

/* Caller-owned original live RAM; no hidden ROM tables or globals. */
typedef struct {
    uint8_t scene[360];        /* 0x800DEA20 */
    uint8_t input[64];         /* 0x8004E428, all four controllers */
    uint8_t prepare_masks[8];  /* 0x800481E4, BE16 x4 */
    uint8_t prepare_output[256]; /* 0x800DF5F8 */
    uint32_t prepare_control;  /* 0x800C7A04 */
    uint32_t event;            /* 0x800DEB98 */
} T64VOriginalSetupStateM468;
typedef struct {
    unsigned prepare_calls;
    unsigned initialize_calls;
    unsigned clamped_triplets;
    unsigned downstream_calls;
    unsigned input_clears;
    uint32_t effective_flags;
    int16_t actual_stage;
    int16_t requested_stage;
    T64VOriginalMode2ConfirmResultM466 stage2;
    T64VOriginalStage3ReadyM467 stage3;
} T64VOriginalSetupResultM468;

/* One original setup-handler ACTIVE event:
 * real PREPARE + real INITIALIZE + M31 count latch/input override,
 * followed by real stage2 confirm OR M467 stage3 completion.
 * Requested internal stage must be2 or3, phase6/8/10 must still equal
 * requested phase, selected player0..3. M31 determines effective input:
 * selected-controller +6|+10 can replace incoming aggregate flags.
 * Only ACTIVE (0x9000) without WAIT (0x4000) is implemented here.
 * Idle/cancel/negative-wait and unsupported input return -1 atomically.
 *
 * Stage2 requests3; a DISTINCT later call derives actual3 from it.
 * Stage3 queues phase5/7/9 but does not run the later worker.
 * Does not poll hardware, generate input, schedule events or init board.
 * Caller authenticates ROM at the application boundary.
 * 0 success; -1 invalid/unsupported state, NULL or overlapping report.
 * All supplied state/result bytes are unchanged on refusal. */
int t64v_original_setup_active_m468(
    T64VOriginalSetupStateM468 *state,uint32_t incoming_flags,
    T64VOriginalSetupResultM468 *out);
#endif
