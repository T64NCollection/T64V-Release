#include "alternate_dynamic_dl_table.h"
#define T64V_ROM_BIAS UINT32_C(0x7FFFF400)
static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
           ((uint32_t)p[2]<<8)|(uint32_t)p[3];
}
int t64v_alternate_dynamic_dl_table_base(const uint8_t *rom,
    size_t rom_size, uint32_t *out_n64_ram_address)
{
    size_t hi_off=(size_t)(UINT32_C(0x8001C704)-T64V_ROM_BIAS);
    size_t lo_off=(size_t)(UINT32_C(0x8001C708)-T64V_ROM_BIAS);
    size_t other_hi=(size_t)(UINT32_C(0x8001C4B8)-T64V_ROM_BIAS);
    size_t other_lo=(size_t)(UINT32_C(0x8001C4BC)-T64V_ROM_BIAS);
    uint32_t hi,lo,other_hi_word,other_lo_word;
    if(rom==NULL || out_n64_ram_address==NULL || rom_size!=8388608U ||
       rom[0]!=0x80U || rom[1]!=0x37U || rom[2]!=0x12U || rom[3]!=0x40U ||
       hi_off>rom_size-4U || lo_off>rom_size-4U ||
       other_hi>rom_size-4U || other_lo>rom_size-4U) return -1;
    hi=be32(rom+hi_off);lo=be32(rom+lo_off);
    other_hi_word=be32(rom+other_hi);other_lo_word=be32(rom+other_lo);
    if((hi&UINT32_C(0xFFFF0000))!=UINT32_C(0x3C140000) ||
       (lo&UINT32_C(0xFFFF0000))!=UINT32_C(0x26940000) ||
       other_hi_word!=hi || other_lo_word!=lo) return -1;
    *out_n64_ram_address=((hi&UINT32_C(0xFFFF))<<16)+
        (uint32_t)(int32_t)(int16_t)(lo&UINT32_C(0xFFFF));
    return 0;
}
uint32_t t64v_alternate_dynamic_dl_word_address(uint32_t base,
    uint32_t selector)
{
    return base+(selector<<2);
}
