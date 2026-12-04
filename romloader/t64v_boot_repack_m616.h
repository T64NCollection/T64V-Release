#ifndef T64V_BOOT_REPACK_M616_H
#define T64V_BOOT_REPACK_M616_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t handle,width,height,payload_bytes;
    uint8_t payload[7344];
} T64VBootRepackM616;
/* Original context A table order: 26 strip resources, then 158 split
 * plane resources. Raw indexed payload retained, not RGBA conversion. */
int t64v_rom_boot_repack_m616(T64VRom *,unsigned,T64VBootRepackM616 *);

typedef struct {
    uint32_t handle;
    uint8_t header[8];
} T64VBootTextureSourceM991;
/* Read the header once for startup allocation and check it against
 * the stream when the texture is loaded. */
int t64v_rom_boot_texture_source_m991(T64VRom *,unsigned,T64VBootTextureSourceM991 *);
int t64v_rom_boot_repack_from_source_m991(T64VRom *,unsigned,
    const T64VBootTextureSourceM991 *,T64VBootRepackM616 *);
#endif
