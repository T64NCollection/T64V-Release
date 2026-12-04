#ifndef T64V_BOARD_STREAM_M649_H
#define T64V_BOARD_STREAM_M649_H
#include "t64v_game_lists_m636.h"
#include "../../romloader/t64v_board_labels_m642.h"
#include "../../romloader/t64v_secondary_board_m648.h"
/* Source metadata cached once per authenticated ROM. */
typedef struct {
    T64VTextPreview font;
    T64VBoardLabelTextM642 labels;
    T64VBoardModeTextM643 modes;
    T64VBoardResultTextM647 result;
    T64VSecondaryAssetsM648 secondary;
    unsigned ready;
} T64VBoardAssetsM649;
typedef struct {
    uint32_t word_count,next_cursor,primary_end[4],secondary_end[4];
    uint8_t scratch[32];
} T64VBoardStreamM649;
/* Full eight-call board stream, source dispatcher prefix included.
 * Caller owns output words, capacity in words. Atomic publication.
 * No renderer, GPU, or implicit modifications to session/scratch. */
int t64v_board_assets_m649(T64VRom *,T64VBoardAssetsM649 *);
int t64v_board_stream_m649(T64VRom *,const T64VColdGraphicsM623 *,const T64VBoardAssetsM649 *,
    const uint8_t [32],uint32_t,uint32_t *,size_t,T64VBoardStreamM649 *);
/* Explicit disposable command buffer, report remains atomic on failure. */
int t64v_board_stream_scratch_m666(T64VRom *,const T64VColdGraphicsM623 *,const T64VBoardAssetsM649 *,
    const uint8_t [32],uint32_t,uint32_t *,size_t,T64VBoardStreamM649 *);
/* Reuse caller-owned disposable grid scratch across boards and frames. */
int t64v_board_stream_workspace_m669(T64VRom *,const T64VColdGraphicsM623 *,const T64VBoardAssetsM649 *,
    const uint8_t [32],uint32_t,uint32_t *,size_t,T64VBoardStreamM649 *,T64VGridDrawM634 *);
#endif
