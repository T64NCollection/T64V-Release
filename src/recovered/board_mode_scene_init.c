#include "board_mode_scene_init.h"

/* Original owner-ROM source Nintendo PC0x80012B78..0x80012B8C
 * (inside original per-active-board initial setup at 0x80012A34).
 *   LH  t7, 0x0006(s1)    ; original scene mode selector
 *   SH  s3, 0x02e4(s0)    ; s3=1 in original source loop
 *   MOVE a0,s0
 *   MOVE a1,s3
 *   JAL 0x800155A0       ; follow-up body NOT reconstructed here
 *   SH  t7, 0x02e8(s0)   ; authentic JAL delay-slot source store
 *
 * Unmodified BE16 is copied. No menu-mode semantic is inferred.
 * The original board pointer is supplied by original global-pointer
 * table and active-mask gate outside this independently verified slice.
 */
int t64v_original_board_mode_scene_init_fragment(
    uint8_t *board, size_t board_size,
    const uint8_t *scene, size_t scene_size)
{
    if(board==NULL || scene==NULL ||
       board_size<0x2eaU || scene_size<8U)return -1;
    board[0x2e4]=0;
    board[0x2e5]=1;
    board[0x2e8]=scene[6];
    board[0x2e9]=scene[7];
    return 0;
}
