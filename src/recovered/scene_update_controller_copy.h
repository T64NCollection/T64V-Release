#ifndef T64V_ORIGINAL_SCENE_UPDATE_CONTROLLER_COPY_H
#define T64V_ORIGINAL_SCENE_UPDATE_CONTROLLER_COPY_H
#include <stdint.h>
/* Original Nintendo 64 ROM no-JAL function 0x80013A90..0x80013BC8,
 * first direct callee of scene5/7/9 UPDATE 0x800150C0.
 * Original 0x8004E428..0x8004E467 carries four live 16B pad slots.
 * Original global 0x800DEB88..94 has four independently valid pointers
 * to live per-player records, with status byte at +0x314 and the two
 * BE16 output halfwords at +0x320/+0x322. Caller supplies those
 * separate records; aliasing source pointer globals is not modelled.
 * Original source return register V1 is OR of signed selected +0x322
 * halfwords when original per-player status byte is nonzero.
 * NO original Nintendo ROM, table bytes, music or imagery embedded. */
typedef struct {
    uint8_t controller_input64[64];
    uint8_t player_status4[4];
    uint8_t player_words_be4[4][4];
    uint32_t source_return_v1;
} T64VOriginalUpdateControllerCopy;
int t64v_original_scene_update_controller_copy(T64VOriginalUpdateControllerCopy *s);

/* Original Nintendo ROM short JAL-free UPDATE callee
 * 0x8001434C..0x8001437C: four live per-player source pointers at
 * original global 0x800DEB88..94, one BE16 store of zero at +0x324
 * for each. Non-aliasing valid records supplied by the native caller. */
typedef struct { uint8_t original_player_field324_be2[4][2]; }
    T64VOriginalUpdatePlayerReset;
int t64v_original_scene_update_player_reset(T64VOriginalUpdatePlayerReset *s);

#endif
