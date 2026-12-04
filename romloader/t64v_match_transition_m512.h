#ifndef T64V_MATCH_TRANSITION_M512_H
#define T64V_MATCH_TRANSITION_M512_H
#include "t64v_final_menu_m511.h"
#include "t64v_outer_setup_m513.h"
typedef struct {
    uint32_t branch,filtered_event,next_pc;
} T64VMatchTransitionM512;
/* Continue the actual confirmed M511 boundary. YES -> selector0;
 * NO -> outer phase6/8/10 at 1FD18, before its scene body. */
int t64v_rom_match_transition_m512(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VFinalMenuM511 *menu,
    T64VMatchTransitionM512 *out);
/* Run actual case0 on the existing boards and caller-owned display arena,
 * preserving the original saved-score memory input. Atomic frame, layout
 * and arena publication, including failures after creation. */
int t64v_rom_rematch_create_m512(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out);
/* M516: genuine all-ready request through new gameplay dispatch;
 * separate case-zero creation includes live old-resource transition. */
int t64v_rom_join_transition_m516(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VOuterSetupM513 *join,T64VMatchTransitionM512 *out);
int t64v_rom_join_create_m516(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out,
    T64VBoardStartResourceM483 *resource);
int t64v_rom_single_transition_m519(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,const T64VOuterSetupM513 *ready,T64VMatchTransitionM512 *out);
int t64v_rom_single_create_m519(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out,
    T64VBoardStartResourceM483 *resource);
int t64v_rom_single_frame_m519(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out);
typedef struct {
    T64VActiveSweepM496 sweep;
    uint32_t result_selector,resource_branch,filtered_event,next_pc;
} T64VSingleEndM520;
/* Live saved records at 800DFA24, not ROM defaults. This completes
 * the original end update and enters selector4, before its body. */
int t64v_rom_single_end_m520(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t *saved,size_t saved_bytes,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VBoardStartResourceM483 *resource,T64VSingleEndM520 *out);
/* Unified non-paused selector3 update. Run the original board sweep
 * once, then dispatch its actual branch4 (continue), branch2 (top-out)
 * or branch3 (B objective). result_selector is zero for continued play.
 * Pause/other selectors remain separate. Same transactional contract. */
int t64v_rom_single_active_m545(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const uint8_t *saved,size_t saved_bytes,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VBoardStartResourceM483 *resource,T64VSingleEndM520 *out);
int t64v_rom_single_replay_m526(T64VRom *rom,T64VBoardCreateLayoutM474 *layout,
    T64VBoardDisplayArenaM475 *arena,const uint8_t *saved,size_t saved_bytes,
    const uint8_t pads[64],T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out);
int t64v_rom_single_exit_m526(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VMatchTransitionM512 *out);
#include "t64v_audio_queue_m489.h"
typedef struct {
    T64VBoardStartResourceM483 resource;
    T64VAudioQueueM489 queue;
} T64VPauseAudioM528;
typedef struct {
    T64VBoardSelector3M492 prefix;
    T64VAudioQueueReportM489 queue;
    uint32_t branch,filtered_event,next_pc;
} T64VPauseM528;
/* Single-player pause entry, paused wait/toggle and resume.
 * Quit confirmation is deliberately refused until its outer transition. */
int t64v_rom_pause_m528(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out);
/* Includes actual quit transition to outer stage1. */
int t64v_rom_pause_m529(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out);
/* Multiplayer pause/resume only. Quit remains a separate transition. */
int t64v_rom_multi_pause_m530(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out);
/* Includes original multiplayer quit-to-join-screen transition. */
int t64v_rom_multi_pause_m531(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VPauseAudioM528 *audio,T64VPauseM528 *out);
/* M546: Caller-owned initialized single-player session. One original
 * UPDATE per invocation. The outer setup boundary is returned intact;
 * main-menu entry and initialization are not part of this adapter.
 * save->working is the original 388-byte decoded image, with the
 * score RAM base 12 bytes earlier. Arena backing remains caller-owned.
 * The caller supplies live audio queue/loader state and stack padding. */
typedef struct {
    T64VMultiFrameM505 *frame;
    T64VBoardCreateLayoutM474 *layout;
    T64VBoardDisplayArenaM475 *arena;
    T64VRoundAudioM510 *audio;
    T64VHighscoreSaveM524 *save;
} T64VSingleSessionM546;
typedef struct {
    uint32_t from_pc,next_pc,filtered_event,branch;
} T64VSingleTickM546;
int t64v_rom_single_tick_m546(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out);
/* M547: Extend M546 to original post-match/pause-quit setup
 * stages0..3. A confirmed single-player ready update and its shared
 * dispatcher tail form one atomic tick; no partial 202D8 exposure.
 * A return to main mode selection is a boundary, not consumed here.
 * Multiplayer selection/start remains outside this single session. */
int t64v_rom_single_session_m547(T64VRom *rom,const uint8_t pads[64],
    const T64VSingleSessionM546 *session,T64VSingleTickM546 *out);
/* Live resource readiness supplied by the owning runtime, never inferred
 * from scene selection. NULL preserves the legacy phase4 boundary. */
typedef struct {uint32_t pending,busy,mode;} T64VMainModeGatesM565;
#endif
