#ifndef T64V_SCORE_EEPROM_VALIDATE_M415_H
#define T64V_SCORE_EEPROM_VALIDATE_M415_H
#include <stddef.h>
#include <stdint.h>

/* Source recovery: original Japanese N64 0x8002545C..0x800256AC
 * and its genuine nested name/initials checker 0x800253F0..0x80025458.
 *
 * a0 = original 32-bit 388B decode/transform return CHECKSUM
 * a1 = original N64 EEPROM STAGING image 392B (integrity at +388)
 * a2 = original DECODED working image 388B.
 *
 * Returns 0 for exactly original N64 valid, 1 for original invalid;
 * -1 for missing/undersized arguments (a deliberate native-only
 * fail-closed safety difference from the unchecked original RAM).
 * Does not mutate buffers, allocate state, read hardware or saves.
 *
 * IMPORTANT: the supplied a0 must be the ORIGINAL DECODER'S real
 * return value; callers MUST NOT manufacture a matching checksum.
 * This validator does not itself calculate original decoder return.
 * No EEPROM storage writes or repair are performed.
 */
#define T64V_N64_SCORE_STAGING_M415 392U
#define T64V_N64_SCORE_DECODED_M415 388U
int t64v_original_score_eeprom_validate_m415(
    uint32_t original_decode_return,
    const uint8_t *original_staging, size_t staging_bytes,
    const uint8_t *original_decoded, size_t decoded_bytes);

/* SOURCE-BOUNDED READ-ONLY SCORE IMPORT for synthetic/local original
 * EEPROM byte images: source 388B decoder (previously original M77
 * MIPS verified), actual N64 V0 return=last encoded word, followed
 * by original M415 validator. Does NOT read a Vita file or EEPROM.
 *
 * Output of 388 decoded bytes is copied ONLY when valid (returns0).
 * Invalid original score bytes return1, malformed arguments -1,
 * both leaving destination and source unchanged. Reject overlapping
 * stage/destination and NEVER write the staging bytes.
 * NO native score HUD, persistent save writes, EEPROM device IO.
 */
int t64v_original_score_eeprom_import_readonly_m415(
    const uint8_t *original_staging, size_t staging_bytes,
    uint8_t *verified_decoded_output, size_t decoded_output_bytes);
#endif
