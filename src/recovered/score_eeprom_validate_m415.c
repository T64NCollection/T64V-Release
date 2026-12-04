#include "score_eeprom_validate_m415.h"
#include "scene_data_word_transform.h"
#include <stdint.h>
#include <string.h>

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
           ((uint32_t)p[2]<<8)|(uint32_t)p[3];
}
/* Original 0x800253F0..0x80025458 returns 0 only on
 * space, period, digits 0..9 and capital ASCII A..Z.
 */
static int original_n64_initial_valid(uint8_t c)
{
    return c==32U || c==46U ||
        (c>=48U && c<=57U) || (c>=65U && c<=90U);
}

int t64v_original_score_eeprom_validate_m415(
    uint32_t original_decode_return,
    const uint8_t *original_staging, size_t staging_bytes,
    const uint8_t *original_decoded, size_t decoded_bytes)
{
    size_t flag,category,mode,rank;
    if(original_staging==0 || original_decoded==0 ||
       staging_bytes<T64V_N64_SCORE_STAGING_M415 ||
       decoded_bytes<T64V_N64_SCORE_DECODED_M415)
        return -1;
    /* Original source BEQL at 0x80025490; caller a0 is the
     * ORIGINAL decode/transform return word. No invented hash.
     */
    if(original_decode_return!=read_be32(original_staging+388U))
        return 1;
    if(read_be32(original_decoded)!=UINT32_C(0x54543634))
        return 1;
    /* Source 0x800254C4..0x8002552C 24 packed flag bytes.
     * Source ANDI 0xFE accepts exactly 0 or 1.
     */
    for(flag=4U;flag<28U;flag++)
        if((original_decoded[flag]&UINT8_C(0xFE))!=0U)
            return 1;
    /* Original 0x80025550..0x8002567C:
     * three outer groups × three original modes × five
     * descending high-score entries; 40B/mode,120B/group.
     */
    for(category=0U;category<3U;category++) {
        for(mode=0U;mode<3U;mode++) {
            uint32_t prior=0;
            for(rank=0U;rank<5U;rank++) {
                size_t base=120U*category+40U*mode+8U*rank;
                uint32_t score=read_be32(original_decoded+base+28U);
                /* MIPS signed SLT with positive 1e9; any high-bit
                 * score is negative, but then fails >=6000 below.
                 */
                if((score&UINT32_C(0x80000000))!=0U ||
                   score>=UINT32_C(1000000000))
                    return 1;
                if(score!=UINT32_C(999999999) &&
                   (score<UINT32_C(6000) ||
                    score%UINT32_C(20)!=0U))
                    return 1;
                if(rank>0U && prior<score)return 1;
                prior=score;
                if(original_decoded[base+35U]>=100U)return 1;
                if(!original_n64_initial_valid(original_decoded[base+32U]) ||
                   !original_n64_initial_valid(original_decoded[base+33U]) ||
                   !original_n64_initial_valid(original_decoded[base+34U]))
                    return 1;
            }
        }
    }
    return 0;
}


int t64v_original_score_eeprom_import_readonly_m415(
    const uint8_t *original_staging, size_t staging_bytes,
    uint8_t *verified_decoded_output, size_t decoded_output_bytes)
{
    uint32_t original_encoded[97U],original_decoded[97U];
    uint8_t decoded_bytes[T64V_N64_SCORE_DECODED_M415];
    uintptr_t stage_addr,output_addr;
    size_t i;
    int verdict;
    if(original_staging==0 || verified_decoded_output==0 ||
       staging_bytes<T64V_N64_SCORE_STAGING_M415 ||
       decoded_output_bytes<T64V_N64_SCORE_DECODED_M415)
        return -1;
    stage_addr=(uintptr_t)original_staging;
    output_addr=(uintptr_t)verified_decoded_output;
    /* No source staging writes, including through destination alias.
     * Range arithmetic checked before addition to avoid wrap.
     */
    if(stage_addr>UINTPTR_MAX-T64V_N64_SCORE_STAGING_M415 ||
       output_addr>UINTPTR_MAX-T64V_N64_SCORE_DECODED_M415)
        return -1;
    if(stage_addr<output_addr+T64V_N64_SCORE_DECODED_M415 &&
       output_addr<stage_addr+T64V_N64_SCORE_STAGING_M415)
        return -1;
    for(i=0U;i<97U;i++)
        original_encoded[i]=read_be32(original_staging+i*4U);
    if(t64v_original_scene_data_word_transform(
        original_decoded,original_encoded,388U,97U)!=0)
        return -1;
    for(i=0U;i<97U;i++) {
        uint32_t w=original_decoded[i];
        decoded_bytes[4U*i]=(uint8_t)(w>>24);
        decoded_bytes[4U*i+1U]=(uint8_t)(w>>16);
        decoded_bytes[4U*i+2U]=(uint8_t)(w>>8);
        decoded_bytes[4U*i+3U]=(uint8_t)w;
    }
    /* Genuine original N64 source decoder ends at 0x8000D0F4:
     * JR RA delay slot MOVE V0,A2. A2 is the final raw SOURCE
     * word after 97 original source-word iterations, not a
     * SHA/CRC, last *decoded* word, or synthetic checksum.
     */
    verdict=t64v_original_score_eeprom_validate_m415(
        original_encoded[96U],original_staging,staging_bytes,
        decoded_bytes,sizeof(decoded_bytes));
    if(verdict==0)
        memcpy(verified_decoded_output,decoded_bytes,sizeof(decoded_bytes));
    return verdict;
}
