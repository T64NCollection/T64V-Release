#ifndef T64V_SCENE_STATE6810_ENTRY_H
#define T64V_SCENE_STATE6810_ENTRY_H
#include <stdint.h>

/* Source-first original Japanese N64 Tetris64.
 * Raw INTERNAL scene states6,8,10 share owner-ROM handler
 * 0x8001FD18. THIS RECOVERS THE COMMON ENTRY ONLY:
 * original source0x8001FD18..0x8001FDBC.
 *
 * Live original N64 scene RAM0x800DEA20..+0x7f,
 * plus live input0x8004E428 60B. All 16-bit fields
 * BE (original MIPS LH/SH); no Nintendo ROM data.
 *
 * Source stops at original0x8001FDC0 MODE DISPATCH,
 * or original0x800200B0 COMMON COMPLETION after
 * original negative-wait callback. Neither downstream
 * branch is executed by this partial source routine.
 */
typedef struct {
    uint8_t scene_ram[128]; /* source0x800DEA20 */
    uint8_t runtime_input[60]; /* source0x8004E428 */
    uint32_t global_event; /* source0x800DEB98 */
    uint32_t dispatch_token; /* source0x800C82A4 */
} T64VOriginalScene6810Entry;

enum T64VOriginalScene6810EntryCall {
    T64V_SCENE6810_ENTRY_PREPARE=1, /* original0x800220C0 */
    T64V_SCENE6810_ENTRY_INITIALIZE=2, /* original0x8001F50C */
    T64V_SCENE6810_ENTRY_NEGATIVE_WAIT=3 /* original0x8001DC08 */
};
enum T64VOriginalScene6810Next {
    T64V_SCENE6810_NEXT_MODE_DISPATCH=1, /* 0x8001FDC0 */
    T64V_SCENE6810_NEXT_COMMON_COMPLETION=2 /* 0x800200B0 */
};
typedef void (*T64VOriginalScene6810EntryInvoke)(
    void *opaque,int original_callback,
    T64VOriginalScene6810Entry *source_live,
    uint32_t meaningful_a0,uint32_t meaningful_a1);

int16_t t64v_scene6810_read_s16(
    const T64VOriginalScene6810Entry *s,unsigned offset);
void t64v_scene6810_write_s16(
    T64VOriginalScene6810Entry *s,unsigned offset,int16_t value);

/* Source flags are ORIGINAL a3 input OR from actual
 * M27 N64 live runtime reducer, NOT invented button
 * semantics. source_next and source_flags_out must
 * be non-NULL; NULL arguments are rejected BEFORE
 * callbacks or source mutation. Special dynamic
 * selected/index reads are checked for memory safety
 * AFTER original external PREPARE and INITIALIZE
 * callbacks, which can themselves mutate source RAM.
 * Thus a later -2 dynamic-bounds refusal is NOT
 * transactional and can leave callback/latch writes;
 * this deliberately aborts unsafe emulation rather
 * than reading outside provided owner-runtime memory.
 * The original N64 code has no such bounds guards.
 * Returns original callback count2/3 or negative.
 */
int t64v_original_scene6810_entry(
    T64VOriginalScene6810Entry *s,
    uint32_t original_a3_flags,
    T64VOriginalScene6810EntryInvoke invoke,void *opaque,
    int *source_next,uint32_t *source_flags_out);
#endif
