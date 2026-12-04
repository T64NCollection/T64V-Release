#ifndef T64V_SCENE_JOIN_RENDER_M729_H
#define T64V_SCENE_JOIN_RENDER_M729_H
#include <stddef.h>
#include <stdint.h>

/* Ordered source requests from the regular multiplayer join branch of
 * 0x80024084..0x80024AD4, including the physical-slot body at
 * 0x80022EDC..0x8002318C. Only phase 6/category 0/stage 1/choice 1 is
 * supported. ROM locators identify owner-ROM data; no asset bytes are
 * embedded. This is request recovery, not a complete RDP renderer. */
enum {
    T64V_JOIN_RENDER_LIST_M729 = 1,
    T64V_JOIN_RENDER_VALUE_M729 = 2,
    T64V_JOIN_RENDER_TEXT_M729 = 3,
    T64V_JOIN_RENDER_SETUP_DL_M729 = 4
};
#define T64V_JOIN_RENDER_MAX_M729 15U

/* Exclude the display-list cursor. All args preserve original 32-bit
 * representations; unused entries are zero.
 * LIST, leaf 0x800222E8: [a1 table, a2 alpha, a3 mask, sp+16 index, 0].
 *   Mask/index are signed source arguments; -1 is UINT32_MAX here.
 * VALUE, leaf 0x80022480: [a1 table, a2 selected, a3 value, 0, 0].
 *   Selection and values are derived from unsigned source bytes.
 * TEXT, leaf 0x8001C380: [a1 string, a2 x, a3 y, sp+16 style, sp+20 rgba].
 *   Coordinates preserve signed source integer arguments; style/rgba
 *   retain their raw words. All supported coordinates are positive.
 * SETUP_DL, stores at 0x80022F08/0x80022F0C:
 *   [0x06000000, 0x80045AA0, 0, 0, 0]. */
typedef struct {
    uint32_t kind;
    uint32_t args[5];
} T64VJoinRenderCommandM729;
typedef struct {
    uint32_t count;
    T64VJoinRenderCommandM729 commands[T64V_JOIN_RENDER_MAX_M729];
} T64VJoinRenderRequestM729;

/* Reads the first 360 scene bytes. Rejects unsupported scenes, invalid
 * editing fields, null/overlapping/wrapping buffers or short input.
 * Ignored status bits and inactive option bytes remain ignored, as in
 * the original branch. Output is untouched on failure; unused output
 * commands and args are zero on success. */
int t64v_original_join_render_m729(const uint8_t *scene, size_t bytes,
                                  T64VJoinRenderRequestM729 *out);
#endif
