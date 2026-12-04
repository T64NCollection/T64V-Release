#ifndef T64V_ALTERNATE_GLYPH_RGBA8888_BATCH_H
#define T64V_ALTERNATE_GLYPH_RGBA8888_BATCH_H
#include <stddef.h>
#include <stdint.h>
/* 40 packed 16x16 big-endian RGBA5551 tiles to 40 RGBA8888 images.
 * Caller owns 20480 input and 40960 output bytes. No GPU upload here. */
int t64v_alternate_glyph_rgba8888_batch(const uint8_t *rgba16_tiles,
    size_t input_bytes, uint8_t *rgba8888_tiles, size_t output_bytes);
#endif
