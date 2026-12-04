#include "alternate_glyph_atlas_layout.h"
int t64v_alternate_glyph_atlas_tile_offset(unsigned tile_index,
    uint32_t *source_byte_offset)
{
    unsigned strip, column;
    if (source_byte_offset==0 || tile_index>=40U) return -1;
    if (tile_index<16U) {strip=0U;column=tile_index;}
    else if (tile_index<26U) {strip=1U;column=tile_index-16U;}
    else if (tile_index<36U) {strip=2U;column=tile_index-26U;}
    else {strip=3U;column=tile_index-36U;}
    *source_byte_offset=strip*8192U+column*32U;
    return 0;
}
