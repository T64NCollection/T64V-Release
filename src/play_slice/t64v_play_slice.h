#ifndef T64V_PLAY_SLICE_H
#define T64V_PLAY_SLICE_H
#include "../../romloader/t64v_rom_reader.h"
#include "../../romloader/t64v_next_piece.h"
#include "../recovered/piece_promote.h"
#include "../recovered/marked_rows.h"
#include <stdint.h>

/*
 * DEVELOPER-ONLY first playable vertical slice.
 *
 * Reuses behaviorally verified ORIGINAL N64 routines and actual
 * SHA256-verified owner-ROM piece data for a single board.
 * The glue/scheduling here is NOT YET original game-worker parity
 * verified: original N64 sim rate, scene/score/lock ordering and
 * 2-4 player rules still need recovery.
 *
 * Call t64v_slice_tick only on a selected PROVISIONAL worker tick,
 * independently of Vita 60Hz presentation. All cell shapes and
 * original ROM timing tables load only from owner ROM at runtime.
 * This module contains ZERO original game-asset bytes.
 */
enum {
    T64V_SLICE_FALLING=1,
    T64V_SLICE_CLEAR_FLASH=2,
    T64V_SLICE_CLEAR_CLEANUP=3,
    T64V_SLICE_CLEAR_MOTION=4,
    T64V_SLICE_GAME_OVER=5,
    T64V_SLICE_ERROR=6
};
typedef struct {
    T64VRom *rom;
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES];
    T64VNextPieceState next;
    T64VPiecePromotion piece;
    uint32_t event_bits;
    uint32_t worker_ticks;
    uint32_t pieces_locked;
    uint32_t lines_marked;
    uint32_t seed;
    /* Ephemeral per-active-pattern RAM cache: NOT game assets in
     * executable or repository. Removes repeated disc reads on
     * every 60Hz render; still loaded only from verified owner ROM.
     */
    uint8_t render_shape[25];
    uint8_t render_cached;
    int16_t render_group;
    int16_t render_variant;
    int16_t render_selector;
    int16_t board_width;
    int16_t board_height;
    int16_t interval;
    int16_t phase;
    int error;
} T64VPlaySlice;

/* Initialize with developer-chosen seed. Source original ROM
 * piece generator is used, but this is NOT reproduction of
 * original title-screen seed/profile/game-mode initialization.
 */
int t64v_slice_init(T64VRom *rom,T64VPlaySlice *s,
                    uint32_t seed,int16_t width,int16_t height);

/* Optional performance optimization. Preloads the 7 KiB owner-ROM
 * region covering original 5x5 shape pointer tables, ROM patterns
 * and drop/progression tables, into temporary RAM ONLY after full
 * SHA256 verification. Failure leaves uncached gameplay functional.
 * Raw offsets are functional addresses, NOT embedded game assets.
 */
int t64v_slice_enable_rom_cache(T64VRom *rom);

/* Input bits are original N64 controller semantics, not raw
 * PS Vita button bits:
 *   0x0200 LEFT, 0x0100 RIGHT, 0x0400 SOFT DROP
 *   0x4000 CLOCKWISE, 0x8000 COUNTERCLOCKWISE
 * Pass rotation bits only on user key-down EDGE in prototype;
 * original N64 controller-repeat semantics for rotation will be
 * integrated once full worker call ordering is confirmed.
 */
int t64v_slice_tick(T64VPlaySlice *s,uint16_t original_buttons);

/* Owner-ROM 5x5 pattern for CURRENT ACTIVE piece. Caller
 * renders it in their own simple prototype renderer; never
 * place original ROM pattern data in project source/VPK.
 */
int t64v_slice_active_shape(T64VPlaySlice *s,uint8_t out[25]);

/* Dev-only static board rendering accessors. Grid 20-byte stride,
 * original source code tags in cells+0x378. Pending full rows
 * are represented by original mark bytes at board+0x8C8.
 */
#endif
