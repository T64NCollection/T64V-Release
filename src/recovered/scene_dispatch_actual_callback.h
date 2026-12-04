#ifndef T64V_ORIGINAL_SCENE_DISPATCH_ACTUAL_CALLBACK_H
#define T64V_ORIGINAL_SCENE_DISPATCH_ACTUAL_CALLBACK_H
#include "scene_dispatch_composed.h"
/* Actual original Japanese N64 0x8001CCB0..0x8001CCE0; 12 byte
 * zero writes, including the final original JR RA delay-slot store.
 * Buffers are logical BE32 source memory words, not host byte order.
 * Caller provides at least 360 bytes (90 words) of scene RAM. */
int t64v_original_scene_callback_clear_bytes(uint32_t *scene_words,
                                            uint32_t capacity_words);
/* Full M78 original transform/scene composition with REAL M79 source JAL.
 * No externally invented scene selection/supplemental callback edits.
 * Atomic invalid-state guard: caller input untouched on refusal. */
int t64v_original_scene_dispatch_actual_callback(T64VOriginalSceneDispatchComposed *state);
#endif
