#ifndef T64V_ALTERNATE_ATLAS_LZ_STREAM_H
#define T64V_ALTERNATE_ATLAS_LZ_STREAM_H
#include <stddef.h>
#include <stdint.h>
/* Original ROM stream: 8-byte header (shift,24-bit decoded count,width,height),
 * then MSB-first LZ flags; literal on zero, two-byte backreference on one.
 * Reconstructs 4-byte width/height prefix + decoded bytes in caller buffer.
 * Zero success, -1 malformed/truncated/overlapping. */
int t64v_alternate_atlas_lz_stream(const uint8_t *stream,size_t stream_bytes,
    uint8_t *decoded,size_t decoded_capacity,size_t *decoded_bytes);
#endif
