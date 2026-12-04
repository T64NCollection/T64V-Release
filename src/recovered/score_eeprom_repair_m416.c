#include "score_eeprom_repair_m416.h"
#include "score_eeprom_validate_m415.h"
#include "scene_data_word_encode.h"
#include <stdint.h>
#include <string.h>

static void write32(uint8_t *p,uint32_t word)
{
    p[0]=(uint8_t)(word>>24);
    p[1]=(uint8_t)(word>>16);
    p[2]=(uint8_t)(word>>8);
    p[3]=(uint8_t)word;
}
static uint32_t read32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
        ((uint32_t)p[2]<<8)|(uint32_t)p[3];
}
static int valid_initial(uint8_t x)
{
    return x==32U || x==46U ||
        (x>=48U&&x<=57U) || (x>=65U&&x<=90U);
}
int t64v_original_score_eeprom_repair_m416(
    uint8_t *original_stage,size_t stage_bytes,
    uint8_t *original_work,size_t work_bytes,
    const uint8_t *original_rom_initials,size_t initials_bytes)
{
    uint8_t decoded[388]={0},stage[392]={0};
    uint32_t words[97],encoded[97];
    uintptr_t a,b,c;
    size_t category,mode,rank,i;
    if(original_stage==0 || original_work==0 ||
       original_rom_initials==0 || stage_bytes<392U ||
       work_bytes<388U || initials_bytes<20U)
        return -1;
    a=(uintptr_t)original_stage;
    b=(uintptr_t)original_work;
    c=(uintptr_t)original_rom_initials;
    if(a>UINTPTR_MAX-392U || b>UINTPTR_MAX-388U ||
       c>UINTPTR_MAX-20U)
        return -1;
    if((a<b+388U&&b<a+392U) ||
       (a<c+20U&&c<a+392U) ||
       (b<c+20U&&c<b+388U))
        return -1;
    /* Source 0x80039E90 strcpy copies exactly three characters and
     * a NUL from each original table string. Source branch slot
     * 0x80025328 overwrites terminator with rank metadata 4..0.
     */
    for(i=0;i<5U;i++) {
        const uint8_t *name=original_rom_initials+4U*i;
        if(name[3]!=0U || !valid_initial(name[0]) ||
           !valid_initial(name[1]) || !valid_initial(name[2]))
            return -1;
    }
    write32(decoded,UINT32_C(0x54543634));
    /* remaining decoded+4..27 zero; original 0x80039F40 memset */
    for(category=0;category<3U;category++)
      for(mode=0;mode<3U;mode++)
        for(rank=0;rank<5U;rank++) {
            size_t record=28U+category*120U+mode*40U+rank*8U;
            const uint8_t *name=original_rom_initials+
                ((category+mode+rank)%5U)*4U;
            write32(decoded+record,10000U-1000U*(uint32_t)rank);
            decoded[record+4U]=name[0];
            decoded[record+5U]=name[1];
            decoded[record+6U]=name[2];
            decoded[record+7U]=(uint8_t)(4U-rank);
        }
    for(i=0;i<97U;i++)words[i]=read32(decoded+4U*i);
    if(t64v_scene_data_word_encode(encoded,words,388U,97U)!=0)
        return -1;
    for(i=0;i<97U;i++)write32(stage+4U*i,encoded[i]);
    /* Source original encoder JR RA slot 0x8000CFCC V0=A2,
     * the last source ENCODED word. Source SW at 0x800253DC.
     */
    write32(stage+388U,encoded[96U]);
    if(t64v_original_score_eeprom_validate_m415(
        encoded[96U],stage,sizeof(stage),decoded,sizeof(decoded))!=0)
        return -1;
    memcpy(original_work,decoded,sizeof(decoded));
    memcpy(original_stage,stage,sizeof(stage));
    return 0;
}
