#include "t64v_lock_bridge.h"
#include "t64v_shape5_rom.h"
#include "../src/recovered/collision5.h"

int t64v_rom_lock_shape(T64VRom *rom,T64VOriginalLockState *board) {
    uint8_t shape[25];
    T64VCollisionBoard collision;
    int rc;
    if(!rom || !board || !board->occupied) return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file) return T64V_ROM_ERR_REVISION;
    if(board->board_width<=0 || board->board_width>20 ||
       board->board_height<=0 || board->board_height>32)
        return T64V_ROM_ERR_PARAM;
    rc=t64v_rom_shape5_load(rom,board->active_group,
             board->active_variant,board->display_selector,
             board->alternate_tables,shape);
    if(rc!=T64V_ROM_OK) return rc;
    collision.shape_size_flag=board->active.shape_size;
    collision.board_width=board->board_width;
    collision.board_height=board->board_height;
    collision.piece_x=board->active.piece_x;
    collision.piece_y=board->active.piece_y;
    collision.occupied=board->occupied;
    /* Writer assumes a valid visible placement. Precheck as an
     * adapter safety guarantee, not as a claim of an original call.
     */
    if(board->active.piece_y<0 ||
       !t64v_can_place_shape5(&collision,shape,0,0))
        return T64V_ROM_ERR_BOUND;
    t64v_lock_piece(&board->active,shape,board->occupied);
    return T64V_ROM_OK;
}
