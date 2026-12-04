#ifndef T64V_ORIGINAL_SCENE_WORKER_INIT_HEAD_H
#define T64V_ORIGINAL_SCENE_WORKER_INIT_HEAD_H
#include <stdint.h>
/* M349 source 0x8001CD18..0x8001CDCC original scene INIT HEAD.
 * Original 360-byte RAM clear (memset callback), original scene
 * encoder (source-recovered M347), 3 external initializer JALs, then
 * original owner/root graph records before first allocator returns.
 * This is NOT a full Nintendo init, allocator, renderer or Vita bootstrap. */
typedef struct {
    uint8_t live[360];
    uint32_t encoded_scene[90];
    uint32_t owner_global;     /* original BE LW 0x800DE800 */
    uint32_t root_global;      /* original BE LW 0x800DE804 */
    uint32_t owner_word0;     /* original 0x800DEBA8 */
    uint32_t owner_next;      /* original 0x800DEBAC */
    uint32_t root_word0;      /* original 0x800DEBB0 */
    uint32_t root_next;       /* original 0x800DEBB4 */
} T64VOriginalSceneInitHead;

enum T64VOriginalInitHookType {
    T64V_ORIGINAL_INIT_CONTEXT_A=1, /* 0x80017EF8 */
    T64V_ORIGINAL_INIT_CONTEXT_B=2, /* 0x800209F8 */
    T64V_ORIGINAL_INIT_CONTEXT_C=3, /* 0x8001BE30 */
    T64V_ORIGINAL_INIT_ALLOCATOR=4  /* 0x80004FE8 */
};
/* The actual source bodies of these four callbacks are UNRECOVERED
 * here. The allocator receives source a0=0x80270800,a1=5632; the
 * other three callback argument registers are not asserted. */
typedef int (*T64VOriginalInitHook)(void *ctx,
    enum T64VOriginalInitHookType type,
    T64VOriginalSceneInitHead *staged,
    uint32_t a0,uint32_t a1);
/* Atomic staging and safety guard. No default game-mode state other
 * than source-proven source initial zero scene and exact owner topology. */
int t64v_original_scene_worker_init_head(T64VOriginalSceneInitHead *state,
    T64VOriginalInitHook hook,void *context);
#endif
