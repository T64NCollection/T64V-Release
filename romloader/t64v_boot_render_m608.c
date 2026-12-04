#include "t64v_boot_render_m608.h"
#include "t64v_boot_render_m599_internal.h"
#include "t64v_boot_small_m598.h"
int t64v_boot_render_acquire_m608(T64VRom *rom,T64VBootWorkerM580 *w,
    T64VBootRenderM593 *g,uint32_t payload,uint32_t scratch)
{
    return t64v_boot_render_acquire_decode_m599(rom,w,g,payload,scratch,t64v_rom_game_image_m608);
}

int t64v_boot_render_prepare_game_m861(T64VRom *rom, T64VBootWorkerM580 *w,
    const T64VBootRenderM593 *g, uint32_t payload, uint32_t scratch,
    T64VBootRenderDeliveryM861 *delivery)
{
    return t64v_boot_render_prepare_delivery_m861(rom, w, g, payload, scratch,
        t64v_rom_decode_staged_game_image_m863, false, delivery);
}
