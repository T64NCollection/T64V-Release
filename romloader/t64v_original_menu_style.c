#include "t64v_original_menu_style.h"
#include "scene4_render_request.h"
#include <string.h>
#define BIAS UINT32_C(0x7ffff400)
static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static int16_t be16s(const uint8_t *p)
{
    uint32_t v=((uint32_t)p[0]<<8)|p[1];
    return (int16_t)(v<32768U?(int32_t)v:(int32_t)v-65536);
}
int t64v_original_menu_style_load(T64VRom *rom, T64VOriginalMenuStyle *out)
{
    uint8_t code[100],records[128];
    T64VOriginalMenuStyle stage;
    uint32_t a,b,c,d,e,f,g;
    unsigned i;
    if(rom==NULL || !rom->fully_verified || out==NULL)return -1;
    if(t64v_rom_read(rom,UINT32_C(0x80022330)-BIAS,code,sizeof(code))!=T64V_ROM_OK ||
       t64v_rom_read(rom,UINT32_C(0x80046b78)-BIAS,records,sizeof(records))!=T64V_ROM_OK)return -1;
    a=be32(code+8);b=be32(code+12);c=be32(code);d=be32(code+20);
    e=be32(code+92);f=be32(code+84);g=be32(code+96);
    /* Validate instruction kinds/registers before decoding their operands. */
    if((a>>16)!=0x3c15U || (b>>16)!=0x36b5U || (c>>16)!=0x3c1eU ||
       (d>>16)!=0x37deU || (e>>16)!=0x2403U || (f>>16)!=0x3c03U ||
       (g>>16)!=0x3463U || be32(records+16)!=0 || be32(records+112)!=0)return -1;
    memset(&stage,0,sizeof(stage));
    stage.palette.override_rgba=(a<<16)|(b&65535U);
    stage.palette.alternate_rgba=(c<<16)|(d&65535U);
    stage.palette.selected_rgba=(uint32_t)(int32_t)be16s(code+94);
    stage.palette.normal_rgba=(f<<16)|(g&65535U);
    for(i=0;i<6U;++i) {
        const uint8_t *p=records+(i==0U?0U:32U+16U*(i-1U));
        if(be32(p)==0)return -1;
        stage.flag12[i]=be16s(p+12);stage.flag14[i]=be16s(p+14);
    }
    stage.ready=1;*out=stage;return 0;
}
int t64v_original_menu_colors(const T64VOriginalMenuStyle *style,
    uint16_t halfword, int16_t initializer, int16_t parameter,
    T64VOriginalMenuColors *out)
{
    T64VOriginalScene4RenderRequest request;
    T64VOriginalMenuColors stage;
    unsigned i;
    if(style==NULL || !style->ready || out==NULL)return -1;
    (void)t64v_original_scene4_render_request(0,halfword,initializer,parameter,&request);
    memset(&stage,0,sizeof(stage));
    stage.first_label=halfword==0?0U:1U;stage.count=halfword==0?1U:5U;
    for(i=0;i<stage.count;++i) {
        unsigned label=stage.first_label+i;
        stage.rgba[i]=t64v_original_render_record_color(style->flag12[label],
            style->flag14[label],i,request.selected_index,(uint8_t)request.alpha,
            (uint32_t)request.selection_mask,&style->palette);
    }
    *out=stage;return 0;
}
