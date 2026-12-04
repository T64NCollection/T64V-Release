#include "t64v_boot_render_m599.h"
#include "t64v_boot_render_m599_internal.h"
#include "t64v_boot_small_m598.h"
int t64v_boot_render_acquire_m599(T64VRom *rom,T64VBootWorkerM580 *w,
    T64VBootRenderM593 *g,uint32_t payload,uint32_t scratch)
{
    return t64v_boot_render_acquire_decode_m599(rom,w,g,payload,scratch,t64v_rom_boot_small_m598);
}
