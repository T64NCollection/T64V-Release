#include "t64v_boot_board_m606.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/board_create_return_m478.h"
#include <stdlib.h>
#include <string.h>
int t64v_boot_board_m606(T64VRom *rom,const T64VColdEntryM605 *in,
    T64VBoardCreateLayoutM474 *layout,T64VBoardDisplayArenaM475 *arena,
    const uint8_t *saved,size_t saved_bytes,uint32_t resource,T64VMultiFrameM505 *out)
{
    if(!rom||!arena||!arena->capacity||arena->capacity>0x700U)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {in,sizeof(*in)},{layout,sizeof(*layout)},{arena,sizeof(*arena)},
        {arena->bytes,arena->capacity},{saved,saved_bytes},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,8)||!in||!layout||!out||!arena->bytes||
       in->worker.stop_pc!=0x80015104U||in->slot.index||in->slot.active_ordinal||
       in->slot.stop_pc!=0x80012ae4U||in->prefix.global_word!=1U)return -1;
    T64VMultiFrameM505 *n=calloc(1,sizeof(*n));
    uint8_t *storage=malloc(arena->capacity);
    if(!n||!storage){free(n);free(storage);return T64V_ROM_ERR_MEMORY;}
    memcpy(storage,arena->bytes,arena->capacity);
    n->setup=in->setup;n->entry=in->entry;n->graph=in->graph;n->worker=in->worker;
    T64VBoardCreatePrefixM471 prefix=in->prefix;
    T64VBoardCreateLoopM477 loop={.slot=in->slot,.layout=*layout,.arena=*arena};
    loop.arena.bytes=storage;n->finish.global_800dd554=resource;
    int rc=t64v_rom_board_create_loop_m477(rom,&n->setup,&n->entry,&prefix,&loop,saved,saved_bytes);
    if(!rc)rc=t64v_original_board_create_return_m478(&n->setup,&n->entry,&prefix,&loop.slot);
    if(!rc)rc=t64v_rom_board_create_finish_m479(rom,&n->setup,&n->entry,&prefix,&loop.slot,&n->finish);
    if(!rc){n->slot=loop.slot;*layout=loop.layout;memcpy(arena->bytes,storage,arena->capacity);
        arena->cursor=loop.arena.cursor;*out=*n;}
    free(storage);free(n);return rc;
}
