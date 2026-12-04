#ifndef T64V_ORIGINAL_SCENE_DISPATCH_JUMP_TABLE_H
#define T64V_ORIGINAL_SCENE_DISPATCH_JUMP_TABLE_H
#include <stdint.h>
/* Original N64 0x8001F6FC..0x8001F728. Caller supplies ORIGINAL verified
 * owner-ROM table entries; this library never embeds Nintendo table data. */
#define T64V_ORIGINAL_SCENE_TABLE_ENTRIES 18U
typedef struct {
    uint16_t current_scene; /* original unsigned LHU at 0x800DEA34 */
    uint16_t reserved;
    uint32_t dispatch_token; /* original SW zero at 0x800C82A4 */
    uint32_t source_targets[T64V_ORIGINAL_SCENE_TABLE_ENTRIES];
    uint32_t selected_pc; /* diagnostic native output, NOT original RAM */
} T64VOriginalSceneJumpTable;
/* Original always clears dispatch_token, even for out-of-range index.
 * Native requires an authenticated owner ROM table supplied by caller;
 * valid range targets must be aligned in original source handler region.
 * Invalid table pointer fails atomically; out-of-range scene is valid and
 * takes original 0x800202D8 default branch WITHOUT indexing the table. */
int t64v_original_scene_dispatch_jump_table(T64VOriginalSceneJumpTable *s);
#endif
