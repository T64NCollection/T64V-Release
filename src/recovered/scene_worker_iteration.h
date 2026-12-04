#ifndef T64V_ORIGINAL_SCENE_WORKER_ITERATION_H
#define T64V_ORIGINAL_SCENE_WORKER_ITERATION_H
#include <stdint.h>
/* Source original N64 gameworker ONE iteration 0x80020534..0x800205C0,
 * with the original branch back to 0x80020534. External JAL bodies
 * remain caller-provided; this DOES NOT replace controller poll, OS
 * scheduler or actual other-scene dispatcher. */
typedef struct {
    uint8_t live[192];        /* original 0x800DEA20 .. 0x800DEADF */
    uint32_t pending;         /* original 0x800DD550 */
    uint32_t busy;            /* original 0x80042EE8 */
    uint32_t tick_available;  /* original 0x800DD554 */
    uint32_t event_word;      /* original 0x800469C4 */
    uint32_t frame_token;     /* original 0x800C82A0 */
} T64VOriginalWorkerIteration;

enum T64VOriginalWorkerCallback {
    T64V_ORIGINAL_WORKER_POLL=1,      /* 0x80028740 */
    T64V_ORIGINAL_WORKER_EVENT=2,     /* 0x800251FC */
    T64V_ORIGINAL_WORKER_DISPATCH=3,  /* 0x8001F554 */
    T64V_ORIGINAL_WORKER_EMPTY=4,     /* 0x800116D8 */
    T64V_ORIGINAL_WORKER_SUBMIT=5     /* 0x80028530 */
};
/* Only authentic source-significant a0/a1/a2 are exposed: original
 * POLL(a0=0x800C8230,a1=guest_sp+108,a2=1), and source SUBMIT
 * (a0=0x800C8248,a1=guest_sp+64,a2=1). For other hooks these fields
 * are all zero and are intentionally NOT claimed to equal live MIPS a regs.
 * Context callbacks can mutate staged live and original globals.
 * N64 source 0x800205B4 sets pending=1 BEFORE SUBMIT is invoked.
 * Any callback returning failure rejects entire staged native state;
 * external callback effects outside state are not transactional. */
typedef int (*T64VOriginalWorkerHook)(void *context,
    enum T64VOriginalWorkerCallback kind,
    T64VOriginalWorkerIteration *staged,
    uint32_t a0,uint32_t a1,uint32_t a2);
/* guest_sp: same modeled original stack pointer used to construct the
 * two source stack-based callback arguments, not a real Vita address.
 * mask bit0=EVENT, bit1=EMPTY, bit2=SUBMIT. POLL+DISPATCH always called.
 * Nonzero failure leaves state and mask unchanged. */
int t64v_original_scene_worker_iteration(
    T64VOriginalWorkerIteration *state,
    uint32_t guest_sp,T64VOriginalWorkerHook hook,
    void *context,uint32_t *mask_out);
int t64v_worker_finish_and_poll_m712(T64VOriginalWorkerIteration *,uint32_t,
    T64VOriginalWorkerHook,void *,uint32_t *);
#endif
