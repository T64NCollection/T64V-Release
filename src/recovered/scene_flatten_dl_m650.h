#ifndef T64V_SCENE_FLATTEN_DL_M650_H
#define T64V_SCENE_FLATTEN_DL_M650_H
#include <stddef.h>
#include <stdint.h>
typedef struct {uint32_t words,lists,max_depth;} T64VFlatReportM650;
/* Expand source G_DL push, list-local no-push tail jump and G_ENDDL. No execution of GPU commands.
 * Input and output host-endian command words. Resolver reads BE pairs.
 * Bounded depth, command reads, output; no output publication on refusal. */
int t64v_flatten_dl_m650(const uint32_t *,size_t,int (*)(void *,uint32_t,void *,size_t),
    void *,uint32_t *,size_t,T64VFlatReportM650 *);
/* Disposable destination: may contain a partial stream on failure.
 * Report remains transactional; caller must never publish failed scratch. */
int t64v_flatten_scratch_m666(const uint32_t *,size_t,int (*)(void *,uint32_t,void *,size_t),
    void *,uint32_t *,size_t,T64VFlatReportM650 *);
/* Stable source bytes for one expansion. Tags are reset on every call.
 * A NULL cache preserves per-visit reads for general resolvers. */
#define T64V_COMMAND_CACHE_SIZE_M754 256U
typedef struct {
    uint32_t addresses[T64V_COMMAND_CACHE_SIZE_M754];
    uint32_t pairs[T64V_COMMAND_CACHE_SIZE_M754][2];
} T64VCommandCacheM754;
int t64v_flatten_scratch_m754(const uint32_t *,size_t,int (*)(void *,uint32_t,void *,size_t),
    void *,uint32_t *,size_t,T64VFlatReportM650 *,T64VCommandCacheM754 *);
#endif
