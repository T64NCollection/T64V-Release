#ifndef T64V_ORIGINAL_SCENE_DISPATCH_PRELUDE_H
#define T64V_ORIGINAL_SCENE_DISPATCH_PRELUDE_H
#include <stdint.h>
/* Original scene dispatcher 0x8001F5B4..0x8001F62C; one bounded
 * post-graphics-work source segment, NOT actual N64 frame frequency.
 * The original JAL to 0x8001CCB0 remains an EXTERNAL callback.
 * When callback_override is set, the caller supplies its controlled
 * post-JAL effects on the three original mutable scene fields. */
typedef struct {
    uint32_t event_word;               /* 0x800DEB98 */
    uint32_t previous_event_word;      /* 0x800469C8 */
    int16_t scene_previous;            /* 0x800DEA32 */
    int16_t scene_current;             /* 0x800DEA34 */
    int16_t scene_next;                /* 0x800DEA36 */
    int16_t supplemental_previous;    /* 0x800DEA64 */
    int16_t supplemental_current;     /* 0x800DEA66 */
    uint32_t callback_override;       /* test-controlled EXTERNAL effects */
    int16_t callback_scene_current;
    int16_t callback_scene_next;
    int16_t callback_supplemental_current;
    uint32_t callback_calls;
} T64VOriginalSceneDispatchPrelude;
int t64v_original_scene_dispatch_prelude(T64VOriginalSceneDispatchPrelude *state);
#endif
