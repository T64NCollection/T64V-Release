#include "t64v_vadpcm.h"

enum { VECTOR_SAMPLES = 8, COEFFICIENT_SCALE = 2048 };

static uint32_t read_be32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
           ((uint32_t)data[2] << 8) | data[3];
}

int t64v_vadpcm_book_read(T64VVadpcmBook *book, const uint8_t *data, size_t length)
{
    if (!book || !data || length < 8 || read_be32(data) != 2)
        return -1;
    uint32_t predictors = read_be32(data + 4);
    if (!predictors || predictors > T64V_VADPCM_MAX_PREDICTORS ||
        length != 8 + 4 * VECTOR_SAMPLES * predictors)
        return -1;

    T64VVadpcmBook next = {.predictors = predictors};
    const uint8_t *bytes = data + 8;
    for (unsigned predictor = 0; predictor < predictors; ++predictor) {
        for (unsigned row = 0; row < 2; ++row) {
            for (unsigned i = 0; i < VECTOR_SAMPLES; ++i) {
                int value = ((unsigned)bytes[0] << 8) | bytes[1];
                next.coefficients[predictor][row][i] = value >= 32768 ? value - 65536 : value;
                bytes += 2;
            }
        }
    }
    *book = next;
    return 0;
}

static int16_t clamp_sample(int64_t value)
{
    /* Predictor arithmetic uses floor division, including for negatives. */
    int64_t sample = value / COEFFICIENT_SCALE;
    if (value < 0 && value % COEFFICIENT_SCALE)
        --sample;
    if (sample < INT16_MIN)
        return INT16_MIN;
    if (sample > INT16_MAX)
        return INT16_MAX;
    return (int16_t)sample;
}

static void decode_vector(const uint8_t *bytes, unsigned scale,
                          const int16_t coefficients[2][VECTOR_SAMPLES],
                          T64VVadpcmHistory *history, int16_t *output)
{
    int residuals[VECTOR_SAMPLES];
    int unit = 1 << scale;
    for (unsigned i = 0; i < VECTOR_SAMPLES; ++i) {
        int v = bytes[i / 2];
        v = (i & 1U) ? (v & 15) : (v >> 4);
        residuals[i] = (v >= 8 ? v - 16 : v) * unit;
    }
    for (unsigned i = 0; i < VECTOR_SAMPLES; ++i) {
        int64_t predicted = (int64_t)coefficients[0][i] * history->earlier +
                            (int64_t)coefficients[1][i] * history->latest;
        for (unsigned j = 0; j < i; ++j)
            predicted += (int64_t)coefficients[1][i - 1 - j] * residuals[j];
        output[i] = clamp_sample(predicted + residuals[i] * COEFFICIENT_SCALE);
    }
    history->earlier = output[VECTOR_SAMPLES - 2];
    history->latest = output[VECTOR_SAMPLES - 1];
}

int t64v_vadpcm_decode_frame(const T64VVadpcmBook *book, const uint8_t *frame, size_t length,
                             T64VVadpcmHistory *history, int16_t *output)
{
    if (!book || !frame || !history || !output || length != T64V_VADPCM_FRAME_BYTES ||
        !book->predictors || book->predictors > T64V_VADPCM_MAX_PREDICTORS)
        return -1;
    unsigned predictor = frame[0] & 15U;
    unsigned scale = frame[0] >> 4;
    if (predictor >= book->predictors || scale > 12)
        return -1;

    T64VVadpcmHistory next = *history;
    decode_vector(frame + 1, scale, book->coefficients[predictor], &next, output);
    decode_vector(frame + 5, scale, book->coefficients[predictor], &next, output + VECTOR_SAMPLES);
    *history = next;
    return 0;
}
