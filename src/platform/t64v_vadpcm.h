#ifndef T64V_VADPCM_H
#define T64V_VADPCM_H

#include <stddef.h>
#include <stdint.h>

enum {
    T64V_VADPCM_FRAME_BYTES = 9,
    T64V_VADPCM_FRAME_SAMPLES = 16,
    T64V_VADPCM_MAX_PREDICTORS = 16,
};

typedef struct {
    unsigned predictors;
    int16_t coefficients[T64V_VADPCM_MAX_PREDICTORS][2][8];
} T64VVadpcmBook;

typedef struct {
    int16_t earlier, latest;
} T64VVadpcmHistory;

/* Read a big-endian order-2 book with an eight-byte header.
 * Length is the exact header and coefficients size. */
int t64v_vadpcm_book_read(T64VVadpcmBook *book, const uint8_t *data, size_t length);

/* Decode one 9-byte, 4-bit-residual frame to 16 mono samples. Zero the
 * history at sample start, or initialize it from the last two samples
 * of a saved predictor state when resuming. Scale must be 0 through 12.
 * Inputs and output must be disjoint. On error no output is modified. */
int t64v_vadpcm_decode_frame(const T64VVadpcmBook *book, const uint8_t *frame, size_t length,
                             T64VVadpcmHistory *history, int16_t *output);

#endif
