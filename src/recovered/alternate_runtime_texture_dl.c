#include "alternate_runtime_texture_dl.h"
int t64v_alternate_runtime_texture_dl(
    uint32_t display_list_pointer, T64VRuntimeRead32 read32,
    void *context, T64VAlternateRuntimeTextureDL *out)
{
    uint32_t w[14];
    unsigned i;
    if (read32 == 0 || out == 0 ||
        (display_list_pointer & 7U) != 0U ||
        display_list_pointer < UINT32_C(0x80000000) ||
        display_list_pointer > UINT32_C(0x807FFFC8)) return -1;
    for (i=0;i<14U;++i)
        if (read32(context,display_list_pointer+4U*i,&w[i])!=0) return -1;
    /* Original live M221 seven GBI command pairs: SetTextureImage,
     * SetTile, LoadSync, LoadBlock, SetTile, SetTileSize, EndDL. */
    if ((w[0]&UINT32_C(0xFF000000))!=UINT32_C(0xFD000000) ||
        (w[2]&UINT32_C(0xFF000000))!=UINT32_C(0xF5000000) ||
        w[4]!=UINT32_C(0xE6000000) || w[5]!=0U ||
        (w[6]&UINT32_C(0xFF000000))!=UINT32_C(0xF3000000) ||
        (w[8]&UINT32_C(0xFF000000))!=UINT32_C(0xF5000000) ||
        (w[10]&UINT32_C(0xFF000000))!=UINT32_C(0xF2000000) ||
        w[12]!=UINT32_C(0xB8000000) || w[13]!=0U ||
        (w[1]&7U)!=0U || w[1]<UINT32_C(0x80000000) ||
        w[1]>UINT32_C(0x807FFFF8)) return -1;
    out->display_list_pointer=display_list_pointer;
    out->texture_pointer=w[1];
    out->texture_image_command=w[0];
    out->tile_command=w[2];
    out->tile_size_command=w[10];
    out->tile_size_word=w[11];
    return 0;
}
