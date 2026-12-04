#ifndef T64V_ORIGINAL_RESOURCE_SMALL_CONVERTER_MATRIX_H
#define T64V_ORIGINAL_RESOURCE_SMALL_CONVERTER_MATRIX_H
#include <stdint.h>
/* M358 verified 0x800101B4..0x80010254 (stops BEFORE 10258).
 * Original Nintendo helper 0x80027E60 is NOT recovered here: its
 * f0 returns are supplied by the caller, once per original JAL,
 * as source MIPS FPU word data. It is not approximated using sinf.
 * This verifies original 7 row x 8 column float matrix preparation,
 * its helper f12 arguments, and scaled f6 outputs only.
 */
#define T64V_RESOURCE_MATRIX_ROWS 7U
#define T64V_RESOURCE_MATRIX_COLS 8U
#define T64V_RESOURCE_MATRIX_WORDS 56U
typedef struct {
    uint32_t helper_results[T64V_RESOURCE_MATRIX_WORDS];
    uint32_t helper_arguments[T64V_RESOURCE_MATRIX_WORDS];
    uint32_t float_table[T64V_RESOURCE_MATRIX_WORDS];
} T64VOriginalResourceSmallConverterMatrix;
/* Strict 32-bit float N64 intermediate arithmetic, helper inputs
 * extracted for independent original ROM MIPS verification. Caller
 * must supply finite helper f0 words; no actual ROM assets retained. */
int t64v_original_resource_small_converter_matrix(
    T64VOriginalResourceSmallConverterMatrix *state);
#endif
