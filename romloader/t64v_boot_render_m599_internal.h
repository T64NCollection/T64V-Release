#ifndef T64V_BOOT_RENDER_M599_INTERNAL_H
#define T64V_BOOT_RENDER_M599_INTERNAL_H
#include "t64v_boot_render_m593.h"
#include <stdbool.h>
typedef int (*T64VBootImageDecoderM599)(T64VRom *,uint32_t,uint8_t *);

typedef struct {
    uint8_t *image;
    T64VBootResourceInitM591 transition;
    uint32_t payload, scratch;
} T64VBootRenderDeliveryM861;

/* Success updates the staged worker and transfers ownership of image to
 * the caller. The caller keeps the renderer unchanged until commit and
 * frees image after committing or discarding the delivery. Pass true for
 * a decoder that may leave some of the target pixels unchanged. */
int t64v_boot_render_prepare_delivery_m861(T64VRom *, T64VBootWorkerM580 *,
    const T64VBootRenderM593 *, uint32_t, uint32_t, T64VBootImageDecoderM599, bool,
    T64VBootRenderDeliveryM861 *);
int t64v_boot_render_prepare_game_m861(T64VRom *, T64VBootWorkerM580 *,
    const T64VBootRenderM593 *, uint32_t, uint32_t, T64VBootRenderDeliveryM861 *);
#ifdef T64V_BACKGROUND_PREP_M898
#include "t64v_background_prep_m898.h"
/* Experimental shared delivery transaction using the matching private
 * cache or original synchronous fallback. No live caller yet. */
int t64v_boot_render_prepare_cached_game_m898(T64VRom *, T64VBootWorkerM580 *,
    const T64VBootRenderM593 *, uint32_t, uint32_t, T64VBootRenderDeliveryM861 *,
    const T64VBackgroundPrepM898 *, uint64_t source, uint64_t session);
#endif
void t64v_boot_render_commit_delivery_m861(T64VBootRenderM593 *,
    const T64VBootRenderDeliveryM861 *);

int t64v_boot_render_acquire_decode_m599(T64VRom *,T64VBootWorkerM580 *,
    T64VBootRenderM593 *,uint32_t,uint32_t,T64VBootImageDecoderM599);
#endif
