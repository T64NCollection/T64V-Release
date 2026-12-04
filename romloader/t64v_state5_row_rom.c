#include "t64v_state5_row_rom.h"
#include "../src/recovered/board_state5_row_bridge.h"
#include "../src/recovered/board_row_generator.h"

#define ORIGINAL_ROW_COLOR_TABLE_OFF UINT32_C(0x000465C4)

typedef struct {
    uint8_t owner_rom_cell;
} T64VState5RomCtx;

static void source_original_row_gen(
    void *opaque,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t row) {
    const T64VState5RomCtx *ctx=(const T64VState5RomCtx *)opaque;
    /* All source geometry/callback states are preflighted,
     * including each generated row bound. After original
     * owner-ROM table byte is read, NO further IO occurs.
     */
    (void)t64v_original_generate_board_row(
        board,row,ctx->owner_rom_cell);
}

int t64v_rom_state5_after_step(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t *pending_source_state) {
    T64VState5RomCtx ctx={0};
    int32_t count,player,width,height;
    int16_t next;
    int rc;
    if(!rom || !board || !pending_source_state)
        return T64V_ROM_ERR_PARAM;
    if(!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    count=t64v_read_be16(board+0x2F4U);
    if(count!=0) {
        width=t64v_read_be16(board+0x374U);
        height=t64v_read_be16(board+0x376U);
        player=t64v_read_be16(board+0x312U);
        if(width<7 || width>20 || height<1 || height>32 ||
           player<0 || player>3)return T64V_ROM_ERR_BOUND;
        rc=t64v_rom_read(rom,
            ORIGINAL_ROW_COLOR_TABLE_OFF+(uint32_t)player,
            &ctx.owner_rom_cell,1);
        if(rc!=T64V_ROM_OK)return rc;
    }
    /* On source count zero, the original MIPS code never
     * invokes the generator, so invalid geometry or ROM
     * player index is not consulted or dereferenced.
     */
    next=t64v_original_state5_with_row_repair(
        board,count!=0?source_original_row_gen:NULL,&ctx);
    /* Pending source state may legitimately be any signed
     * original halfword, including INT16_MIN. We completed
     * all native preflight checks ABOVE, so never treat a
     * valid source pending-state value as an error sentinel.
     */
    *pending_source_state=next;
    return T64V_ROM_OK;
}
