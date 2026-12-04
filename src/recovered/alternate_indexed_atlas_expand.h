#ifndef T64V_ALTERNATE_INDEXED_ATLAS_EXPAND_H
#define T64V_ALTERNATE_INDEXED_ATLAS_EXPAND_H
#include <stddef.h>
#include <stdint.h>
/* Original PC0x80011070..11190: signed 16-bit header dimensions,
 * palette lookup for each byte index, big-endian 16-bit output.
 * Atlas bytes and 256-entry palette are caller-owned; output preflighted.
 * Returns 0 on decode, 1 when original no-op gate applies, -1 invalid.
 */
int t64v_alternate_indexed_atlas_expand(const uint8_t *resource,
    size_t resource_bytes, const uint8_t *palette_be16,
    size_t palette_bytes, uint8_t *out, size_t output_bytes,
    int nonzero_mode);
#endif
