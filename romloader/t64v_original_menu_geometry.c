#include "t64v_original_menu_geometry.h"
#include <stdint.h>
#include <string.h>
#define ROM_BIAS UINT32_C(0x7ffff400)
#define TABLE_PC UINT32_C(0x80046b78)
static const uint32_t label_pcs[6]={
    UINT32_C(0x8004b1f4),UINT32_C(0x8004b204),
    UINT32_C(0x8004b210),UINT32_C(0x8004b218),
    UINT32_C(0x8004b224),UINT32_C(0x8004b230)
};
static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
           ((uint32_t)p[2]<<8)|(uint32_t)p[3];
}
static int16_t be16s(const uint8_t *p)
{
    uint32_t v=((uint32_t)p[0]<<8)|p[1];
    return (int16_t)((v<32768U)?(int32_t)v:(int32_t)v-65536);
}
int t64v_original_menu_geometry_load(T64VRom *rom,
    const T64VTextPreview *preview,T64VOriginalMenuGeometry *out)
{
    uint8_t records[128];
    T64VOriginalMenuGeometry stage;
    unsigned i;
    memset(&stage,0,sizeof(stage));
    if(rom==NULL || !rom->fully_verified || preview==NULL ||
       !preview->ready || out==NULL)return -1;
    if(t64v_rom_read(rom,TABLE_PC-ROM_BIAS,records,sizeof(records))
        !=T64V_ROM_OK)return -1;
    /* Original fallback table: one record+terminator, followed by five
     * active menu records+terminator (the two tables are contiguous). */
    if(be32(records+16U)!=0U || be32(records+112U)!=0U)return -1;
    for(i=0;i<6U;++i) {
        const uint8_t *p=records+(i==0U?0U:32U+(i-1U)*16U);
        uint32_t pc=be32(p),flags=be32(p+8U);
        T64VOriginalMenuTextPlacement *g=&stage.labels[i];
        if(pc!=label_pcs[i] || (flags & UINT32_C(0x00fffffc))!=0U ||
           preview->lengths[i]==0U ||
           preview->lengths[i]>=T64V_TEXT_PREVIEW_LABEL_CAPACITY ||
           preview->labels[i][preview->lengths[i]]!=0U)return -1;
        g->source_string_pc=pc;
        g->center_x=be16s(p+4U);
        g->original_y=be16s(p+6U);
        g->spacing=(flags>>24)&255U;
        g->alignment=flags&3U;
        if(t64v_alternate_text_layout(preview->labels[i],
              preview->lengths[i]+1U,preview->selectors,
              sizeof(preview->selectors),preview->widths,
              sizeof(preview->widths),
              (uint32_t)(int32_t)g->center_x,
              (uint32_t)(int32_t)g->original_y,
              g->spacing,g->alignment,&g->text_layout)!=0)return -1;
    }
    *out=stage;
    return 0;
}
