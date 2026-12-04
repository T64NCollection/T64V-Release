#ifndef T64V_ALTERNATE_INDEXED_ATLAS_RESOURCE_H
#define T64V_ALTERNATE_INDEXED_ATLAS_RESOURCE_H
#include <stddef.h>
#include <stdint.h>
/* Original header + 8-bit indices + trailing big-endian 16-bit palette.
 * Does not decode the upstream compressed resource stream itself.
 * Caller owns source/output; output must not overlap source. */
int t64v_alternate_indexed_atlas_resource(const uint8_t *resource,
    size_t resource_bytes, uint8_t *out, size_t output_bytes,
    int nonzero_mode);
#endif
