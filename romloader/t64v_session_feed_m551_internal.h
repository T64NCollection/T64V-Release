#ifndef T64V_SESSION_FEED_M551_INTERNAL_H
#define T64V_SESSION_FEED_M551_INTERNAL_H
#include "t64v_match_transition_m512.h"
#include "t64v_outer_setup_m513.h"
#include "t64v_pad_feed_m551_internal.h"
int t64v_rom_session_pause_feed_m737(T64VRom *,const uint8_t [64],T64VMultiFrameM505 *,
    T64VRoundAudioM510 *,T64VSingleTickM546 *,int,int,T64VPadFeedM551 *);
int t64v_rom_outer_join_feed_m738(T64VRom *,const uint8_t [64],T64VMultiFrameM505 *,
    T64VOuterSetupM513 *,T64VPadFeedM551 *);
int t64v_rom_outer_join_switch_feed_m758(T64VRom *,const uint8_t [64],T64VMultiFrameM505 *,
    T64VOuterSetupM513 *,T64VPadFeedM551 *);
int t64v_rom_rejoin_feed_m738(T64VRom *,const uint8_t [64],const T64VSingleSessionM546 *,
    T64VSingleTickM546 *,T64VPadFeedM551 *);
int t64v_rom_multi_play_feed_m739(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const T64VMultiStackM505 *,const uint8_t [64],T64VMultiFrameM505 *,
    T64VMultiFrameReportM505 *,T64VBoardStartResourceM483 *,T64VPadFeedM551 *);
int t64v_rom_multi_result_feed_m739(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VResultCountdownM507 *,T64VPadFeedM551 *);
int t64v_rom_final_menu_feed_m741(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VFinalMenuM511 *,T64VPadFeedM551 *);
int t64v_rom_match_menu_feed_m741(T64VRom *,const uint8_t [64],const T64VSingleSessionM546 *,
    T64VSingleTickM546 *,T64VPadFeedM551 *);
int t64v_rom_round_decision_feed_m740(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VResultCountdownM507 *,T64VPadFeedM551 *);
int t64v_rom_round_restart_feed_m740(T64VRom *,T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VRoundRestartM509 *,T64VPadFeedM551 *);
int t64v_rom_multi_frame_feed_m736(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const T64VMultiStackM505 *,const uint8_t [64],T64VMultiFrameM505 *,
    T64VMultiFrameReportM505 *,T64VPadFeedM551 *);
int t64v_rom_round_wait_feed_m551(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VRoundRestartM509 *,T64VPadFeedM551 *);
int t64v_rom_objective_restart_feed_m551(T64VRom *,T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VRoundRestartM509 *,T64VPadFeedM551 *);
int t64v_rom_round_start_feed_m551(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VRoundAudioM510 *,T64VRoundConfirmM510 *,T64VPadFeedM551 *);
int t64v_rom_single_result_feed_m551(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VHighscoreSaveM524 *,T64VResultCountdownM507 *,T64VPadFeedM551 *);
int t64v_rom_single_retry_feed_m551(T64VRom *,const T64VBoardCreateLayoutM474 *,
    const uint8_t [64],T64VMultiFrameM505 *,T64VFinalMenuM511 *,T64VPadFeedM551 *);
int t64v_rom_outer_frame_feed_m551(T64VRom *,const uint8_t [64],T64VMultiFrameM505 *,
    T64VOuterSetupM513 *,int,T64VPadFeedM551 *);
int t64v_rom_single_session_feed_m551(T64VRom *,const uint8_t [64],
    const T64VSingleSessionM546 *,T64VSingleTickM546 *,T64VPadFeedM551 *);
int t64v_rom_main_mode_feed_m565(T64VRom *,const uint8_t [64],T64VMultiFrameM505 *,
    uint32_t,uint32_t,uint32_t,T64VOuterSetupM513 *,T64VPadFeedM551 *);
int t64v_rom_session_feed_m565(T64VRom *,const uint8_t [64],
    const T64VSingleSessionM546 *,const T64VMainModeGatesM565 *,T64VSingleTickM546 *,T64VPadFeedM551 *);
#endif
