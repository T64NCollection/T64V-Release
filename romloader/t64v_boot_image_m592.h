#ifndef T64V_BOOT_IMAGE_M592_H
#define T64V_BOOT_IMAGE_M592_H
#include "t64v_rom_reader.h"
#define T64V_BOOT_IMAGE_BYTES_M592 153600U
int t64v_rom_boot_image_handle_m701(T64VRom *,uint32_t handle,int *large);
/* Exact 320x240 BE16 unindexed large-compressed images used in startup
 * and the attract sequence.
 * Small-converter title backgrounds are deliberately unsupported. */
int t64v_rom_boot_image_m592(T64VRom *,uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592]);
#endif
