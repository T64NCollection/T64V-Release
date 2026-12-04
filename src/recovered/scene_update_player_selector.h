#ifndef T64V_ORIGINAL_SCENE_UPDATE_PLAYER_SELECTOR_H
#define T64V_ORIGINAL_SCENE_UPDATE_PLAYER_SELECTOR_H
#include <stdint.h>
/* M98 original Nintendo N64 owner ROM 0x8001445C..0x800144BC.
 * Real original source global signed16 selection at0x800DEA60:
 * source1/2/4/8 select one of four live source RAM player pointers
 * at 0x800DEB88/8C/90/94; other source values select zero.
 * Four source N64 pointer words supplied by caller; no Nintendo
 * table, source ROM bytes/disassembly or media in project files.
 * Full source0x8001502C parent still NOT recovered. */
typedef struct {
    uint8_t source_selector_be2[2];
    uint32_t source_player_pointer_words4[4];
    uint32_t source_return_v0;
} T64VOriginalUpdatePlayerSelector;
int t64v_original_update_player_selector(T64VOriginalUpdatePlayerSelector *s);
#endif
