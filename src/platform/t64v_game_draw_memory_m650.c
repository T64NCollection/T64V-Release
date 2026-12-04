#include "t64v_game_draw_memory_m650.h"
#include "t64v_cold_graphics_read_m625.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include "../recovered/scene_board_palettes_m653.h"
#include <string.h>
#include <stdlib.h>
static int read_game(T64VGameDrawMemoryM650 *m,const T64VColdGraphicsIndexM668 *index,uint32_t addr,void *out,size_t n)
{
    if(!m||!m->rom||!m->owner||!n||n>UINT32_MAX-addr)return -1;
    T64VRom *rom=m->rom;const T64VColdGraphicsM623 *g=m->owner;
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{g,sizeof(*g)},{out,n}};
    if(!t64v_board_buffers_disjoint(r,5)||!rom->fully_verified||g->hook_mask!=15)return -1;
    if(addr>=0x80000400U&&addr<0x8004e3b0U&&n<=0x8004e3b0U-addr){
        /* An authenticated, wholly cached range cannot short-read. The
           ROM reader validates bounds and copies directly from RAM. */
        uint32_t off=addr-0x7ffff400U;
        if(rom->cache&&off>=rom->cache_start&&
            (uint64_t)(off-rom->cache_start)+n<=rom->cache_size)
            return t64v_rom_read(rom,off,out,n);
        /* Reader may report a short IO read. Keep output transactional. */
        uint8_t local[64];uint8_t *tmp=n<=sizeof(local)?local:malloc(n);if(!tmp)return -1;
        int rc=t64v_rom_read(rom,addr-0x7ffff400U,tmp,n);
        if(!rc)memcpy(out,tmp,n);
        if(tmp!=local)free(tmp);
        return rc;
    }
    /* Worker startup runs the original deterministic 18AC0 palette
       initializer before publishing board graphics. Preserve its exact
       contiguous source RAM extent, including adjacent player palettes. */
    if(addr>=T64V_BOARD_PALETTE_BASE_M653&&
       addr<T64V_BOARD_PALETTE_BASE_M653+T64V_BOARD_PALETTE_BYTES_M653&&
       n<=T64V_BOARD_PALETTE_BASE_M653+T64V_BOARD_PALETTE_BYTES_M653-addr){
        uint8_t palette[T64V_BOARD_PALETTE_BYTES_M653];
        if(t64v_board_palettes_m653(palette,sizeof(palette)))return -1;
        memcpy(out,palette+addr-T64V_BOARD_PALETTE_BASE_M653,n);return 0;
    }
    const T64VColdSessionM613 *s=&g->session;
    /* Actual source prepare-pattern output, four 64-byte player banks. */
    if(addr>=0x800df5f8U&&addr<0x800df6f8U&&n<=0x800df6f8U-addr){
        memcpy(out,s->palette.prepare_output+addr-0x800df5f8U,n);return 0;
    }
    if(s->state>=2&&s->state<=3&&s->arena_cursor>=T64V_BOARD_DISPLAY_BASE&&
       s->arena_cursor-T64V_BOARD_DISPLAY_BASE<=sizeof(s->arena)&&addr>=T64V_BOARD_DISPLAY_BASE&&
       addr<s->arena_cursor&&n<=s->arena_cursor-addr){
        memcpy(out,s->arena+addr-T64V_BOARD_DISPLAY_BASE,n);return 0;
    }
    return index?t64v_cold_graphics_read_indexed_m668(index,addr,out,n):t64v_cold_graphics_read_m625(g,addr,out,n);
}
int t64v_game_draw_read_m650(void *ctx,uint32_t addr,void *out,size_t n)
{
    return read_game(ctx,NULL,addr,out,n);
}
int t64v_game_draw_read_indexed_m668(void *ctx,uint32_t addr,void *out,size_t n)
{
    T64VIndexedGameMemoryM668 *m=ctx;
    if(!m||!m->index||m->index->owner!=m->memory.owner)return -1;
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{m->index,sizeof(*m->index)},{out,n}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    return read_game(&m->memory,m->index,addr,out,n);
}
int t64v_game_draw_read32_m650(void *ctx,uint32_t addr,uint32_t *out)
{
    T64VGameDrawMemoryM650 *m=ctx;
    if(!m||!m->rom||!m->owner||(addr&3U))return -1;
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{m->rom,sizeof(*m->rom)},{m->rom->cache,m->rom->cache_size},
        {m->owner,sizeof(*m->owner)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,5))return -1;
    uint8_t bytes[4];int rc=t64v_game_draw_read_m650(ctx,addr,bytes,4);
    if(!rc)*out=t64v_read_be32(bytes);
    return rc;
}
