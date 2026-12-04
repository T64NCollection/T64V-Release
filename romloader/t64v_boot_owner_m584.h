#ifndef T64V_BOOT_OWNER_M584_H
#define T64V_BOOT_OWNER_M584_H
#include "t64v_boot_construct_m581.h"
/* ROM-backed constructor: no caller-supplied texture bytes. The plan's
 * resources pointer must be NULL; virtual addresses and other unresolved
 * startup service results are still supplied explicitly. */
int t64v_rom_boot_owner_m584(T64VRom *,const T64VBootPlanM581 *,
    uint32_t copy_base,uint32_t command_base,uint32_t guest_payload,
    T64VOriginalInitHook,void *,T64VBootRuntimeM581 *);
#endif
