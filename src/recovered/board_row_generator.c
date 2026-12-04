#include "board_row_generator.h"
#include "board_rng.h"

int t64v_original_generate_board_row(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t original_row,uint8_t original_rom_cell_byte) {
    uint8_t positions[20];
    uint32_t seed,selected_mask=0U;
    uint32_t initial,second,draw;
    int32_t width,height,count,i,available,selection;

    if(!board)return -1;
    width=t64v_read_be16(board+0x374U);
    height=t64v_read_be16(board+0x376U);
    if(width<7 || width>20 || height<1 || height>T64V_ROW_GENERATOR_MAX_HEIGHT ||
       original_row<0 || original_row>=height)return -1;

    /* Original 0x80015830 N64 per-board RNG-B at +0x18.
     * Source 0x17A0C / 0x17A18 consumes TWO calls before
     * choosing original number of columns in [3,7].
     */
    seed=t64v_read_be32(board+0x18U);
    initial=t64v_board_rng_b(&seed);
    second=t64v_board_rng_b(&seed);
    count=(int32_t)((((initial+second)*UINT32_C(5))>>17)+3U);

    /* Original N64 0x17A44..0x17A64 initializes the
     * stack list 0,1,...,width-1 as original LBU bytes.
     */
    for(i=0;i<width;i++)positions[i]=(uint8_t)i;

    /* Original 0x17A70..0x17AB0:
     * source MULTU(random16, remaining) then MFLO >>16,
     * select source array element, overwrite it with
     * last remaining element, accumulate SLLV bit.
     * Original code never needs to swap the last back.
     */
    for(i=0;i<count;i++) {
        available=width-i;
        draw=t64v_board_rng_b(&seed);
        selection=(int32_t)((draw*(uint32_t)available)>>16);
        selected_mask|=UINT32_C(1) <<
              ((uint32_t)positions[selection]&31U);
        positions[selection]=positions[available-1];
    }

    /* MIPS 0x17AE4..0x17B10 emits one CELL byte from
     * owner-ROM per selected bit; all other columns are
     * zero. Uses original fixed 20-byte row stride.
     */
    for(i=0;i<width;i++) {
        const uint32_t bit=(selected_mask>>((uint32_t)i&31U))&1U;
        board[0x378U+(uint32_t)original_row*20U+(uint32_t)i]=
            bit?original_rom_cell_byte:0;
    }
    t64v_write_be32(board+0x18U,seed);
    return 0;
}
