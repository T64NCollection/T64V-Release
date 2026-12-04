#ifndef T64V_OUTER_SETUP_M513_H
#define T64V_OUTER_SETUP_M513_H
#include "t64v_multi_frame_m505.h"

typedef enum {
    T64V_OUTER_SETUP_SELECT = 1,
    T64V_OUTER_SETUP_CONFIRM,
    T64V_OUTER_SETUP_CANCEL,
    T64V_OUTER_SETUP_TIMEOUT,
    T64V_OUTER_SETUP_JOIN_ENTRY,
    T64V_OUTER_SETUP_JOIN_UPDATE,
    T64V_OUTER_SETUP_JOIN_START,
    T64V_OUTER_SETUP_SINGLE_START
} T64VOuterSetupActionM513;

typedef struct {
    uint32_t action, clamped_triplets, input_clears;
    uint32_t filtered_event, next_pc;
} T64VOuterSetupM513;

/* Original 8001FD18 through its return to the shared dispatcher tail at
 * 800202D8. Flags and connected count must match the live controller
 * records. The dispatcher fills filtered_event and next_pc separately. */
int t64v_rom_outer_setup_body_m513(T64VRom *rom, T64VOriginalSetupStateM468 *setup,
    uint32_t flags, uint32_t connected, T64VOuterSetupM513 *report);

/* Execute the original first setup screen after a final-match NO, then
 * encode the result and decode the next scheduled input. The next entry
 * can be the setup handler (including newly requested stage 1), or the
 * mode-selection handler after cancel/timeout. Frame and report commit
 * together. A first-entry audio resource load requires disabled audio. */
int t64v_rom_outer_setup_m513(T64VRom *rom, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VOuterSetupM513 *report);
/* M514 stage1: original single-player game-type body and full update.
 * Multiplayer stops at the actual 1EBE4 call before its body; only
 * body API returns that boundary, full frame refuses it atomically. */
int t64v_rom_outer_gametype_body_m514(T64VRom *rom, T64VOriginalSetupStateM468 *setup,
    uint32_t flags, uint32_t connected, T64VOuterSetupM513 *report);
int t64v_rom_outer_gametype_m514(T64VRom *rom, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VOuterSetupM513 *report);
/* M515 ordinary multiplayer joining, with actual physical board input.
 * A start request stops before the shared dispatcher tail (202D8).
 * Other supported updates complete the encode/decode round trip. */
int t64v_rom_outer_join_m515(T64VRom *rom,const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report);
/* Ordinary single-player settings and ready. Ready confirmation returns
 * the actual common-tail boundary, not a fabricated gameplay frame. */
int t64v_rom_outer_settings_m518(T64VRom *rom,const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report);
int t64v_rom_outer_ready_m518(T64VRom *rom,const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report);
/* Phase4 main-mode body, not the shared worker tail. Caller supplies live
 * resource gates (DD550/42EE8/42EE4). OPTION/title/negative timeout
 * transitions are refused atomically; category0..2 are supported. */
int t64v_rom_main_mode_body_m562(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    uint32_t pending,uint32_t busy,uint32_t mode,T64VOuterSetupM513 *out);
/* Cold owner supplies the real DD554 resource word for B/title return. */
int t64v_rom_cold_main_mode_m693(T64VRom *,T64VOriginalSetupStateM468 *,
    uint32_t,uint32_t,uint32_t,T64VOuterSetupM513 *,uint32_t *);
/* Linked phase4 worker, including original shared tail and next dispatch.
 * Same explicit live gates as M562; no inferred resource readiness. */
int t64v_rom_main_mode_frame_m564(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,uint32_t pending,uint32_t busy,uint32_t mode,
    T64VOuterSetupM513 *out);
/* Cold setup path: no retained post-match result, stage0..3 single
 * player. Multiplayer join body and live board construction are boundaries. */
int t64v_rom_cold_setup_body_m603(T64VRom *,T64VOriginalSetupStateM468 *,
    uint32_t flags,uint32_t connected,T64VOuterSetupM513 *);
/* Cold ordinary multiplayer join body, with the actual decoded physical
 * board records. Commits setup, board input latches and report together.
 * JOIN_START reports the original phase5 request; the cold session must
 * retain its construction boundary until that route is integrated. */
int t64v_rom_cold_join_body_m727(T64VRom *,T64VOriginalSetupStateM468 *,
    uint32_t flags,uint32_t connected,T64VBoardCreateSlotM472 *,T64VOuterSetupM513 *);
#endif
