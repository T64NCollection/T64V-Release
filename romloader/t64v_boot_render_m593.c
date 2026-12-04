#include "t64v_boot_render_m593.h"
#include "t64v_boot_render_m599_internal.h"
#include "t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
static int spans(uint32_t a,uint32_t b,uint32_t c)
{
    const uint32_t p[]={a,b,c};
    for(unsigned i=0;i<3;i++){
        if((p[i]&3U)||p[i]<0x80270800U||p[i]>0x80400000U-T64V_BOOT_IMAGE_BYTES_M592)return -1;
        for(unsigned j=0;j<i;j++)
            if(p[i]<p[j]+T64V_BOOT_IMAGE_BYTES_M592&&p[j]<p[i]+T64V_BOOT_IMAGE_BYTES_M592)return -1;
    }
    return 0;
}
#ifdef T64V_BACKGROUND_PREP_M898
#include "t64v_boot_small_m598.h"
static int prepare_delivery(T64VRom *rom, T64VBootWorkerM580 *w,
#else
int t64v_boot_render_prepare_delivery_m861(T64VRom *rom, T64VBootWorkerM580 *w,
#endif
    const T64VBootRenderM593 *g, uint32_t payload, uint32_t scratch,
    T64VBootImageDecoderM599 decode, bool preserve_target, T64VBootRenderDeliveryM861 *delivery
#ifdef T64V_BACKGROUND_PREP_M898
    , const T64VBackgroundPrepM898 *prep, uint64_t source, uint64_t session
#endif
    )
{
    if(!rom||!rom->file||!rom->fully_verified||!w||!g||!decode)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {w,sizeof(*w)},{g,sizeof(*g)},{delivery,sizeof(*delivery)}};
    if(!t64v_board_buffers_disjoint(r,5)||g->selector>1||
       w->output_pending!=1||!w->globals.resource||w->auxiliary_busy||g->transition.gate.busy||
       g->transition.gate.scratch||g->scratch_address)return -1;
    unsigned current=g->selector^1U,target=g->selector;
    if(spans(g->slot_address[0],g->slot_address[1],scratch)||
       spans(g->slot_address[current],payload,scratch))return -1;
    uint8_t *image = malloc(sizeof g->slot[target]);
    if (!image) return T64V_ROM_ERR_MEMORY;

    if (preserve_target)
        memcpy(image, g->slot[target], sizeof g->slot[target]);
    T64VBootWorkerM580 next = *w;
    T64VBootResourceInitM591 transition;
    int rc;
#ifdef T64V_BACKGROUND_PREP_M898
    if (prep) {
        rc = t64v_background_prep_decode_m898(prep,rom,source,session,w->globals.resource,image);
        if (rc==1) rc=0; /* hit is a successful decode, not an acknowledgement */
    } else
#endif
        rc = decode(rom, w->globals.resource, image);
    if (rc) goto done;
    rc = t64v_boot_resource_init_m591(rom, &next.globals.seed,
        g->slot_address[current], payload, scratch, &transition);
    if (rc) goto done;
    next.auxiliary_busy = transition.gate.busy;
    rc = t64v_boot_resource_ack_m590(&next);
    if (rc) goto done;

    *delivery = (T64VBootRenderDeliveryM861){image, transition, payload, scratch};
    *w = next;
    return 0;
done:
    free(image);
    return rc;
}

#ifdef T64V_BACKGROUND_PREP_M898
int t64v_boot_render_prepare_delivery_m861(T64VRom *rom, T64VBootWorkerM580 *w,
    const T64VBootRenderM593 *g, uint32_t payload, uint32_t scratch,
    T64VBootImageDecoderM599 decode, bool preserve_target, T64VBootRenderDeliveryM861 *delivery)
{
    return prepare_delivery(rom,w,g,payload,scratch,decode,preserve_target,delivery,NULL,0,0);
}

/* Opt-in test adapter: the only changed operation is filling private
 * staging pixels. All original validation, transition, seed, and ack
 * operations stay in the same shared transaction. */
int t64v_boot_render_prepare_cached_game_m898(T64VRom *rom, T64VBootWorkerM580 *w,
    const T64VBootRenderM593 *g,uint32_t payload,uint32_t scratch,
    T64VBootRenderDeliveryM861 *delivery,const T64VBackgroundPrepM898 *prep,
    uint64_t source,uint64_t session)
{
    if (!prep || !source || !session) return T64V_ROM_ERR_PARAM;
    return prepare_delivery(rom,w,g,payload,scratch,t64v_rom_decode_staged_game_image_m863,
        false,delivery,prep,source,session);
}
#endif

void t64v_boot_render_commit_delivery_m861(T64VBootRenderM593 *g,
    const T64VBootRenderDeliveryM861 *delivery)
{
    unsigned target = g->selector, current = target ^ 1U;
    memcpy(g->slot[target], delivery->image, sizeof g->slot[target]);
    memcpy(g->scratch, g->slot[current], sizeof g->scratch);
    g->selector = current;
    g->slot_address[target] = delivery->payload;
    g->scratch_address = delivery->scratch;
    g->transition = delivery->transition;
}

int t64v_boot_render_acquire_decode_m599(T64VRom *rom,T64VBootWorkerM580 *w,
    T64VBootRenderM593 *g,uint32_t payload,uint32_t scratch,T64VBootImageDecoderM599 decode)
{
    T64VBootRenderDeliveryM861 delivery;
    int rc = t64v_boot_render_prepare_delivery_m861(rom, w, g, payload, scratch, decode, true, &delivery);
    if (rc) return rc;
    t64v_boot_render_commit_delivery_m861(g, &delivery);
    free(delivery.image);
    return 0;
}

int t64v_boot_render_acquire_m593(T64VRom *rom,T64VBootWorkerM580 *w,
    T64VBootRenderM593 *g,uint32_t payload,uint32_t scratch)
{
    return t64v_boot_render_acquire_decode_m599(rom,w,g,payload,scratch,t64v_rom_boot_image_m592);
}
