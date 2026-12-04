#ifndef T64V_ORIGINAL_CONTROLLER_INACTIVE_RESET_H
#define T64V_ORIGINAL_CONTROLLER_INACTIVE_RESET_H
#include <stdint.h>

/* Exact original Japanese N64 controller descriptor source
 * original 0x8000DF60..0x8000DF6C (JR delay final SB)
 * and original0x8000DF70..0x8000DFBC four-record reset.
 *
 * Each LIVE descriptor is44B; the four live descriptors
 * begin N64 RAM0x8004E470, each separated by44B;
 * original poll counter is RAM0x8004E46C (separate).
 * Caller supplies runtime bytes, not embedded ROM data.
 */
#define T64V_ORIGINAL_CONTROLLER_DESC_BYTES 44U
#define T64V_ORIGINAL_CONTROLLER_DESC_COUNT 4U

/* Original direct inactive reset: descriptor+38=0,
 * big-endian word at descriptor+32=0, descriptor+39=0
 * in original MIPS JR delay slot. Returns -1 on NULL.
 */
int t64v_original_controller_descriptor_clear(uint8_t desc44[44]);

/* Original four-descriptor init sets original LIVE poll counter
 * to0 BEFORE four nested source helper calls at i=0..3.
 * Returns -1 on null, before mutation.
 */
int t64v_original_all_controller_descriptors_clear(
    uint8_t desc176[176],uint32_t *poll_counter);
#endif
