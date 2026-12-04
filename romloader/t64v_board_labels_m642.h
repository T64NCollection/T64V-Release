#ifndef T64V_BOARD_LABELS_M642_H
#define T64V_BOARD_LABELS_M642_H
#include "t64v_text_preview.h"

typedef struct { uint8_t bytes[44]; } T64VBoardLabelTextM642;
typedef struct {
    uint32_t words[344], word_count, next_cursor;
} T64VBoardLabelsM642;

/* Load the five adjacent source strings once; draw uses the existing ROM
 * font metrics and the forty large display lists in Context C. */
int t64v_board_label_text_m642(T64VRom *rom, T64VBoardLabelTextM642 *out);
int t64v_board_labels_m642(const uint8_t *board, size_t board_size,
                          const T64VBoardLabelTextM642 *labels, const T64VTextPreview *font,
                          const uint32_t large_lists[40], uint32_t cursor, T64VBoardLabelsM642 *out);
typedef struct { uint8_t bytes[4][8]; } T64VBoardModeTextM643;
typedef struct {
    T64VBoardLabelsM642 commands;
    uint8_t scratch[32];
} T64VBoardModeLabelM643;

/* 8001B0B8..8001B1E0. Input and result scratch cover 800DE700..800DE71F.
 * Unknown single-player selectors draw the bounded incoming string. */
int t64v_board_mode_text_m643(T64VRom *, T64VBoardModeTextM643 *);
int t64v_board_mode_label_m643(const uint8_t *scene, size_t scene_size,
                               const uint8_t *board, size_t board_size,
                               const T64VBoardModeTextM643 *, const T64VTextPreview *,
                               const uint32_t large_lists[40], const uint8_t scratch[32],
                               uint32_t cursor, T64VBoardModeLabelM643 *);
typedef struct { uint8_t bytes[44]; } T64VBoardResultTextM647;

/* Final board draw at 8001BBFC. result_lists is the Context B pair at
 * 800DEB9C. The result includes the post-draw board text scratch. */
int t64v_board_result_text_m647(T64VRom *, T64VBoardResultTextM647 *);
int t64v_board_result_m647(const uint8_t *scene, size_t scene_size,
                           const uint8_t *board, size_t board_size,
                           const T64VBoardResultTextM647 *, const T64VTextPreview *,
                           const uint32_t large_lists[40], const uint32_t result_lists[2],
                           const uint8_t scratch[32], uint32_t cursor, T64VBoardModeLabelM643 *);
#endif
