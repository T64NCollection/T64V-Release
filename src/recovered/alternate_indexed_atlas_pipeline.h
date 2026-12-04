#ifndef T64V_ALTERNATE_INDEXED_ATLAS_PIPELINE_H
#define T64V_ALTERNATE_INDEXED_ATLAS_PIPELINE_H
#include <stddef.h>
#include <stdint.h>
/* Decode caller-owned uncompressed indexed resource to 40 RGBA16 glyph tiles.
 * Scratch is caller-owned 32768-byte atlas; output is 20480 bytes.
 * Return 0 success, 1 original no-op, -1 malformed input. */
int t64v_alternate_indexed_atlas_pipeline(const uint8_t *resource,
    size_t resource_bytes, uint8_t *scratch_atlas, size_t scratch_bytes,
    uint8_t *out_tiles, size_t out_bytes, int nonzero_mode);
#endif
