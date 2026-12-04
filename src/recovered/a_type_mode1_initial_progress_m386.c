#include "a_type_mode1_initial_progress_m386.h"
#include <stddef.h>
#include <stdint.h>

static int16_t signed_be16(const uint8_t *p)
{
    uint16_t v=(uint16_t)((uint16_t)p[0]<<8 | (uint16_t)p[1]);
    return (v&UINT16_C(0x8000))?
           (int16_t)((int32_t)v-INT32_C(65536)):(int16_t)v;
}
static void write_be16(uint8_t *p, uint16_t v)
{
    p[0]=(uint8_t)(v>>8);
    p[1]=(uint8_t)v;
}

int t64v_original_a_type_mode1_initial_progress_m386(
    uint8_t *board, size_t board_bytes,
    const uint8_t *scene, size_t scene_bytes)
{
    int32_t slot;
    int32_t mode_category;
    size_t offset;
    uint16_t progress;
    if(board==NULL || scene==NULL || board_bytes<0x334U ||
       scene_bytes<100U)return -1;
    if(signed_be16(scene+4)>=2 ||
       signed_be16(board+0x2e8)!=1)return -1;
    /* M389 source N64 PC0x80012B24..74: board+0x2E6 is the
     * scene+0x14-derived 0/1/2 MODE CATEGORY, not a player index.
     * board+0x312 is the distinct current active PLAYER SLOT.
     */
    slot=signed_be16(board+0x312);
    mode_category=signed_be16(board+0x2e6);
    /* The ORIGINAL MIPS does signed shift and address arithmetic and
     * can access any RAM. The SAFE native fragment refuses negatives,
     * overflow and nonexistent decoded scene bytes; its source parity
     * claim is ONLY for supported valid in-bounds caller inputs.
     */
    if(slot<0 || mode_category<0)return -1;
    if((size_t)slot>(SIZE_MAX-98U)/64U)return -1;
    offset=98U+(size_t)slot*64U;
    if((size_t)mode_category>(SIZE_MAX-offset)/9U)return -1;
    offset+=(size_t)mode_category*9U;
    if(offset>=scene_bytes)return -1;
    /* Original N64 PC0x800156E0 reads source scene byte at
     * scene+98+64*board312+9*board2E6 (for RAW MODE1 only).
     * Raw unsigned8 is clamped to100, then written at 3 original
     * BE16 board positions in original MIPS source branch order.
     */
    progress=(uint16_t)scene[offset];
    if(progress>100U)progress=100U;
    write_be16(board+0x2f0,0U);
    write_be16(board+0x332,progress);
    write_be16(board+0x330,progress);
    write_be16(board+0x32e,progress);
    return 0;
}
