#ifndef T64V_SCENE_MODE3_READY_M467_H
#define T64V_SCENE_MODE3_READY_M467_H
#include <stddef.h>
#include <stdint.h>

/* Original 0x8001F360..0x8001F45C: select one of four 64B player
 * records at scene+0x48, mark it active and assign its source layout.
 * Scene bytes are original big-endian RAM, not a host C struct.
 * Layout selector +0x26 is UNSIGNED; selectors >=6 preserve geometry.
 * This is setup metadata, not board initialization or a GPU draw. */
typedef struct {
    int16_t player;
    uint16_t layout;
    unsigned rectangle_written;
} T64VOriginalStage3FinishM467;
int t64v_original_stage3_finish_m467(
    uint8_t *scene,size_t scene_bytes,T64VOriginalStage3FinishM467 *out);

typedef struct {
    int16_t active_phase;
    int16_t queued_phase;
    unsigned callbacks;
    unsigned input_clears;
    T64VOriginalStage3FinishM467 finish;
} T64VOriginalStage3ReadyM467;

/* Compose original M32 MODE3 ACTIVE -> original M295 phase request
 * -> F360 finish -> common queue update -> real M36 four-pad clear.
 * Entry boundary: M31 has ALREADY produced actual internal mode3.
 * effective_flags are its N64 flags, not Sony button bits.
 * Supports original active phases6/8/10, still requested==active,
 * mode+0x2A==3 and valid player0..3. Requires ACTIVE without WAIT.
 * Publishes queued5/7/9, keeps active6/8/10 for a later worker.
 * PREPARE/INITIALIZE, worker timing and board init are not executed.
 *
 * All output changes are atomic. NULL, overlap, wrong byte lengths,
 * unsafe player index or unsupported entry states return -1.
 * Owner ROM authentication belongs at the application boundary.
 * No ROM/media or synthetic notification callbacks are used here. */
int t64v_original_stage3_ready_m467(
    uint8_t *scene,size_t scene_bytes,uint8_t *input,size_t input_bytes,
    uint32_t *event,uint32_t effective_flags,
    T64VOriginalStage3ReadyM467 *out);
#endif
