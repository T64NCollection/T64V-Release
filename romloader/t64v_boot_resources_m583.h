#ifndef T64V_BOOT_RESOURCES_M583_H
#define T64V_BOOT_RESOURCES_M583_H
#include "t64v_rom_reader.h"
#include "../src/recovered/scene_worker_resource_pairs.h"
/* Load the actual 44 original startup 8x8 textures from authenticated
 * ROM handles. All expanded BE16 pixels remain in caller RAM.
 * guest_payload is a virtual reusable lookup/release scratch address,
 * not an original recovered heap allocation. Copy/command arena addresses
 * are supplied by the caller. Output is a resource input to M581. */
int t64v_rom_boot_resources_m583(T64VRom *,uint32_t copy_base,
    uint32_t command_base,uint32_t guest_payload,T64VOriginalSceneResourcePairs *);
#endif
