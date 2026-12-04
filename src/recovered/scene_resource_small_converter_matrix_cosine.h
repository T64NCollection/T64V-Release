#ifndef T64V_ORIGINAL_RESOURCE_SMALL_MATRIX_COSINE_H
#define T64V_ORIGINAL_RESOURCE_SMALL_MATRIX_COSINE_H
#include "scene_resource_small_converter_matrix.h"
/* M360 original M358 7x8 COP1 matrix + source-verifed original N64
 * M360 cosine polynomial helper 0x80027E60..0x80027F9C.
 * No synthetic math-helper return values required: supplies genuine
 * source-equivalent f0 for all 56 original small-converter angles.
 * Frame/texture/resource generation is still not integrated on Vita.
 */
int t64v_original_resource_small_converter_matrix_cosine(
    T64VOriginalResourceSmallConverterMatrix *state);
#endif
