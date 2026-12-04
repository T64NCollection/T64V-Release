#ifndef T64V_ORIGINAL_SCENE_WORKER_RESOURCE_PAIRS_H
#define T64V_ORIGINAL_SCENE_WORKER_RESOURCE_PAIRS_H
#include <stdint.h>
/* M352 original resource loop 0x8001CDFC..0x8001CEBC:
 * 22 pairs of source resource handles, two 128B copies per pair,
 * two original RDP texture-command JALs 0x8001CB10(a2=8),
 * original source 0x800DE808+8*i/0x800DE860+8*i table writes.
 * Nintendo ROM resource LOOKUP 0x800111A4 and release 0x8001123C
 * bodies are NOT recovered by this component. The caller supplies
 * synthetic or ROM-parsed source 128B resources and their original
 * virtual addresses; no copyrighted ROM resource data bundled.
 */
#define T64V_ORIGINAL_RESOURCE_PAIRS 22U
#define T64V_ORIGINAL_RESOURCE_COPY_BYTES 128U
#define T64V_ORIGINAL_RESOURCE_DST_BYTES 5632U
#define T64V_ORIGINAL_RESOURCE_CMD_BYTES 2464U
#define T64V_ORIGINAL_RESOURCE_RDP_CMD_BYTES 56U
typedef struct {
    uint32_t source_address[22][2];
    uint8_t source_data[22][2][128];
    uint32_t copied_base;  /* source first allocator returns v0 */
    uint32_t command_base; /* source second allocator returns v0 */
    uint8_t copied[5632];
    uint8_t commands[2464];
    /* The ORIGINAL source 0x800DE808 physical 44-word table is
     * two contiguous 22-word HALVES, not interleaved pairs:
     * [0..21] first resource, [22..43] second resource. */
    uint32_t command_table[44];
    uint32_t command_end;
} T64VOriginalSceneResourcePairs;
/* The actual original 0x8001CB10 RDP builder is source-proven
 * for a2=8. Builds SEVEN 64-bit command words and returns 56 bytes.
 * Caller command buffer must have at least 56 bytes available.
 * No GPU call; this produces only authentic original command bytes. */
int t64v_original_scene_resource_rdp8(uint8_t *dst,
    uint32_t source_guest_address);
/* Recovered original loop for 22 resource pairs with validated virtual
 * N64 addresses and caller-provided source bytes. Atomic on refusal. */
int t64v_original_scene_resource_pairs(T64VOriginalSceneResourcePairs *state);
#endif
