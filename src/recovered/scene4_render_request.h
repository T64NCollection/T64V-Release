#ifndef T64V_SCENE4_RENDER_REQUEST_H
#define T64V_SCENE4_RENDER_REQUEST_H
#include <stdint.h>

/* Original call setup 0x8002364C..0x800236A0 -> helper0x800222E8.
 * Table fields are original address LOCATORS, not native pointers or data.
 * A future ROM-backed renderer must resolve the records itself. */
typedef struct {
    uint32_t display_list;      /* original a0, caller-owned cursor */
    uint32_t records_table;     /* original a1, original runtime locator */
    uint32_t alpha;             /* original a2 */
    int32_t selection_mask;     /* original a3, signed LH or literal1 */
    int32_t selected_index;     /* original caller SP+16 fifth argument */
} T64VOriginalScene4RenderRequest;

/* Capture the renderer's current halfword BEFORE the later producer update.
 * Zero chooses the fallback record table, mask1,index0; nonzero selects the
 * active table, signed initializer and signed parameter+1 (without SH wrap).
 * No command emission, pointer dereference, state update or frame delay.
 * NULL output returns -1. */
int t64v_original_scene4_render_request(
    uint32_t display_list,
    uint16_t scene_halfword,
    int16_t scene_initializer,
    int16_t scene_parameter,
    T64VOriginalScene4RenderRequest *out);
#endif
