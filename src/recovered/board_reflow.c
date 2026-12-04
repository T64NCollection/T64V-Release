#include "board_reflow.h"
#include <string.h>

static uint8_t *cell(uint8_t *board,int32_t row,int32_t column) {
    return board+0x378U+(uint32_t)(row*20+column);
}
static void move_normal(uint8_t *board,int32_t row,int32_t col,
                        int32_t dest,uint8_t color,int32_t gap) {
    if(dest==row)return;
    *cell(board,row,col)=0;
    board[0x620U+(uint32_t)(dest*20+col)]=(uint8_t)((uint32_t)gap<<3);
    *cell(board,dest,col)=color;
}
void t64v_original_board_reflow(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {

    const int32_t height=t64v_read_be16(board+0x376);
    const int32_t width=t64v_read_be16(board+0x374);
    uint8_t column_destination[20];
    int32_t consumed_rows=0;
    uint32_t shared_mask=0;
    int32_t row;
    /* Original 0x800174F4 calls memset(scratch, height, 20),
     * not bzero: the height is the one-byte fill value.
     */
    memset(column_destination,(uint8_t)height,sizeof(column_destination));
    for(row=height-1;row>=0;row--) {
        const int32_t previous=row-1;
        int32_t col;
        /* Original 0x80017554 ORs this row's +0x1C mask in the
         * DELAY SLOT of its marked-row test: this happens for
         * BOTH marked and unmarked rows. Only the consumed-row
         * counter is conditional on the mark byte.
         */
        shared_mask|=t64v_read_be32(board+0x1cU+(uint32_t)row*4U);
        if(board[0x8c8U+(uint32_t)row]!=0)consumed_rows++;
        for(col=0;col<width;col++) {
            const uint8_t value=*cell(board,row,col);
            const uint8_t color=(uint8_t)(value&15U);
            const uint32_t type=(uint32_t)value&0xf0U;
            int32_t gap,target;
            uint32_t bit;
            if(color==0)continue;
            if(type==0x10U) {
                column_destination[col]=(uint8_t)row;
                col++;
                column_destination[col]=(uint8_t)row;
                continue;
            }
            if(type==0x30U || type==0x80U) {
                /* Original BEQL skips to 0x8001779C with ONE
                 * increment in its delay slot, bypassing the
                 * common increment at 0x80017798. Thus do NOT
                 * skip the next column in native for-loop.
                 */
                continue;
            }
            bit=UINT32_C(1)<<((uint32_t)col&31U);
            if(type==0x40U) {
                const uint32_t both=UINT32_C(3)<<((uint32_t)col&31U);
                const int was_marked=(shared_mask&both)!=0U;
                /* Original BEQZ at 0x80017644 SKIPS the OR when
                 * no bits are set. If some bits already exist,
                 * it expands the shared mask to both columns.
                 */
                if(was_marked)shared_mask|=both;
                /* MIPS 0x80017664 SLT + conditional move chooses
                 * the SMALLER of the two column destinations, not
                 * the larger: a 2x piece must respect the nearer
                 * obstacle in either column.
                 */
                gap=(column_destination[col] < column_destination[col+1]
                     ?column_destination[col] : column_destination[col+1])
                    -row-1;
                if(!was_marked && consumed_rows<gap)
                    gap=consumed_rows;
                target=previous+gap;
                if(target!=previous) {
                    /* Original t4 is row-1: the 2x group's top
                     * origin row precedes its 0x40 bottom half.
                     */
                    uint8_t *source=cell(board,previous,col);
                    uint8_t *dest=cell(board,target,col);
                    source[0]=0;source[1]=0;
                    source[20]=0;source[21]=0;
                    board[0x620U+(uint32_t)(target*20+col)]=(uint8_t)(
                        (uint32_t)gap<<3);
                    dest[0]=(uint8_t)(color|0x10U);
                    dest[1]=(uint8_t)(color|0x20U);
                    dest[20]=(uint8_t)(color|0x40U);
                    dest[21]=(uint8_t)(color|0x80U);
                }
                column_destination[col]=(uint8_t)target;
                col++;
                column_destination[col]=(uint8_t)target;
                continue;
            }
            gap=(int32_t)column_destination[col]-row-1;
            if((shared_mask&bit)==0U && consumed_rows<gap)
                gap=consumed_rows;
            if(type==0xc0U) {
                target=previous+gap;
                if(target!=previous) {
                    uint8_t *src=cell(board,previous,col);
                    uint8_t *dst=cell(board,target,col);
                    src[0]=0;src[20]=0;
                    board[0x620U+(uint32_t)(target*20+col)]=(uint8_t)(
                        (uint32_t)gap<<3);
                    dst[0]=(uint8_t)(color|0x30U);
                    dst[20]=(uint8_t)(color|0xc0U);
                }
            } else {
                target=row+gap;
                move_normal(board,row,col,target,color,gap);
            }
            column_destination[col]=(uint8_t)target;
        }
    }
}
