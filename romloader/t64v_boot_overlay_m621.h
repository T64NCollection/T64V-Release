#ifndef T64V_BOOT_OVERLAY_M621_H
#define T64V_BOOT_OVERLAY_M621_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t command_guest,source_guest[6];
} T64VBootOverlayPlanM621;
typedef struct {
    uint8_t source[6][7196],commands[1720];
    uint32_t payload_bytes[6],command_guest;
} T64VBootOverlayM621;
/* Original Context B 20DE8..21298. Six retained indexed textures,
 * 18 authentic ROM descriptors, one 1720-byte display list. */
int t64v_rom_boot_overlay_m621(T64VRom *,const T64VBootOverlayPlanM621 *,T64VBootOverlayM621 *);
#endif
