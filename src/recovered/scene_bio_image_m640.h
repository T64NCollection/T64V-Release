#ifndef T64V_SCENE_BIO_IMAGE_M640_H
#define T64V_SCENE_BIO_IMAGE_M640_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t words[132], word_count, next_cursor;
} T64VBioImageM640;

/* Board draw 8001A924..8001AE14. read_word resolves Context A guest RAM
 * using the same calling convention as t64v_cold_graphics_read32_m625. */
int t64v_bio_image_m640(const uint8_t *scene, size_t scene_size,
                        const uint8_t *board, size_t board_size,
                        int (*read_word)(void *, uint32_t, uint32_t *), void *ctx,
                        uint32_t cursor, T64VBioImageM640 *out);
#endif
