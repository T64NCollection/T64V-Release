#ifndef T64V_SCENE_BIO_PANEL_M638_H
#define T64V_SCENE_BIO_PANEL_M638_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t words[32], word_count, next_cursor;
} T64VBioPanelM638;

/* Original board renderer 19DC0..19F74, after the board visibility gates. */
int t64v_bio_panel_m638(const uint8_t *scene, size_t scene_size,
                        const uint8_t *board, size_t board_size,
                        uint32_t cursor, T64VBioPanelM638 *out);
#endif
