#ifndef T64V_BOOT_ICONS_M620_H
#define T64V_BOOT_ICONS_M620_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t command_guest,pixel_guest,retained_guest,source_guest[3];
} T64VBootIconsPlanM620;
typedef struct {
    uint8_t retained[11664],pixels[864],commands[192];
    uint32_t table[3],released[3],retained_guest;
} T64VBootIconsM620;
/* Context B 20ADC..20DE8 (third display list complete, before next
 * allocation). Original raw 176x64 indexed texture retained; three
 * expanded icon payloads are copied into shared pixel arena. */
int t64v_rom_boot_icons_m620(T64VRom *,const T64VBootIconsPlanM620 *,T64VBootIconsM620 *);
#endif
