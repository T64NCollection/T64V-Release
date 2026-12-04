#ifndef T64V_ATLAS_PREVIEW_H
#define T64V_ATLAS_PREVIEW_H
#include <stdint.h>
#include "t64v_rom_reader.h"
/* Developer-only optional owner-ROM atlas preview; no ROM bytes in VPK. */
typedef struct { uint8_t rgba8888[40960]; int ready; } T64VAtlasPreview;
int t64v_atlas_preview_load(T64VRom *rom,T64VAtlasPreview *preview);
#endif
