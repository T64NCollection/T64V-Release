#ifndef T64V_SCENE_MODE2_CONFIRM_M466_H
#define T64V_SCENE_MODE2_CONFIRM_M466_H
#include <stddef.h>
#include <stdint.h>

/* Original Tetris64 N64 PC 0x8001E098..0x8001E0D8.
 * This is the actual ACTIVE callback from original internal MODE2,
 * unlike M425/M426's IDLE selection-change callback.
 *
 * Calls ORIGINAL external 0x8000E554(15) first, then reads signed
 * scene+0x2A and SHs its value+1 into scene+0x2C, then ORs global
 * event+0x800. The event store occurs in the JR delay slot.
 *
 * The input-clear body exists in M36 (scene_input_clear), but this
 * fragment delegates it to a caller-supplied callback. That callback
 * can mutate the staged scene/global event; its mutations
 * are retained only on success, and the post-callback +0x2A read
 * follows the exact original temporal order.
 *
 * Scene is caller-owned 360-byte native big-endian original layout.
 * This source fragment itself does NOT check source mode2 or flags:
 * original handler M32 makes that decision; a future application
 * must only invoke it from source's legitimate ACTIVE2 callback.
 * No Nintendo ROM/media, scheduler, graphics or saves in here.
 */
typedef int (*T64VOriginalMode2NotifierM466)(
    void *ctx,uint32_t original_arg,
    uint8_t staged_scene[360],uint32_t *staged_event);

typedef struct {
    int16_t scene_stage_before;
    int16_t scene_stage_after_notifier;
    int16_t requested_stage_after;
    uint32_t event_before;
    uint32_t event_after;
    uint32_t notifier_argument;
    unsigned notifier_count;
} T64VOriginalMode2ConfirmResultM466;

/* 0 on success, -1 on any unsafe input/callback refusal.
 * Fail atomic for scene,event,result. The external callback may have
 * its own opaque effects; the staged scene/event are never partially
 * published to the caller. Does not verify owner ROM (no ROM read).
 */
int t64v_original_mode2_confirm_m466(
    uint8_t *scene,size_t scene_bytes,uint32_t *event,
    T64VOriginalMode2NotifierM466 notify,void *opaque,
    T64VOriginalMode2ConfirmResultM466 *out);
#endif
