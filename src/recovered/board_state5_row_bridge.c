#include "board_state5_row_bridge.h"
#include "board_state5_outcome.h"

typedef struct {
    T64VOriginalRowGenerator generator;
    void *opaque;
} T64VState5BridgeCtx;

static void state5_row_effect(
    void *opaque,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t original_arg) {
    T64VState5BridgeCtx *ctx=(T64VState5BridgeCtx *)opaque;
    /* Preflight below guarantees original a1==1, valid
     * geometry and callable source-dependent row generator.
     */
    (void)t64v_original_state5_row_repair(
        board,original_arg,ctx->generator,ctx->opaque);
}
int16_t t64v_original_state5_with_row_repair(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    T64VOriginalRowGenerator generator,void *opaque) {
    T64VState5BridgeCtx ctx;
    if(!board)return INT16_MIN;
    if(t64v_read_be16(board+0x2F4U)!=0) {
        const int32_t width=t64v_read_be16(board+0x374U);
        const int32_t height=t64v_read_be16(board+0x376U);
        if(!generator || width<=0 || width>20 ||
           height<1 || height>32)
            return INT16_MIN;
    }
    ctx.generator=generator;
    ctx.opaque=opaque;
    return t64v_original_state5_after_step(
        board,state5_row_effect,&ctx);
}
