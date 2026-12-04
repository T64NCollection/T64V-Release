#include "board_create_progress_m473.h"
#include "a_type_mode1_initial_progress_m386.h"
#include <string.h>

static int overlaps(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y ||
           (an && bn && x<y+bn && y<x+an);
}
int t64v_original_board_progress_m473(uint8_t *board,size_t board_bytes,
    const uint8_t *scene,size_t scene_bytes)
{
    int32_t mode,slot,cat,base,offset;
    int16_t level,aux=0;
    unsigned write_aux=0U;
    if(!board || !scene || board_bytes<0x348U || scene_bytes<6U ||
       overlaps(board,board_bytes,scene,scene_bytes))return -1;
    mode=t64v_read_be16(board+0x2e8U);
    slot=t64v_read_be16(board+0x312U);
    cat=t64v_read_be16(board+0x2e6U);
    level=t64v_read_be16(board+0x332U);
    if(t64v_read_be16(scene+4U)<2) {
        if(mode==0) {level=1;write_aux=1U;}
        else if(mode>=1 && mode<=3) {
            base=98+64*slot+9*cat;
            offset=base+3*(mode-1);
            if(offset<0 || (size_t)offset>=scene_bytes ||
               (mode==2 && (size_t)offset+1U>=scene_bytes))return -1;
            /* Reuse earlier verified A-Type path where its stricter
             * nonnegative slot/category and size contract applies. */
            if(mode==1 && slot>=0 && cat>=0 && scene_bytes>=100U)
                return t64v_original_a_type_mode1_initial_progress_m386(
                    board,board_bytes,scene,scene_bytes);
            level=(int16_t)scene[offset];
            if(level>100)level=100;
            if(mode==2)aux=(int16_t)scene[offset+1];
            write_aux=1U;
        }
        /* Other raw modes retain old +332 and +2f0. */
    } else if(mode==0) {
        level=1; /* multiplayer mode0 preserves +2f0 */
    } else {
        offset=125+64*slot+3*cat;
        if(offset<0 || (size_t)offset>=scene_bytes ||
           (size_t)offset+1U>=scene_bytes)return -1;
        level=(int16_t)scene[offset];
        if(level>100)level=100;
        aux=(int16_t)scene[offset+1];write_aux=1U;
    }
    if(write_aux)t64v_write_be16(board+0x2f0U,aux);
    t64v_write_be16(board+0x332U,level);
    t64v_write_be16(board+0x330U,level);
    t64v_write_be16(board+0x32eU,level);
    return 0;
}
int t64v_original_objective_progress_m522(uint8_t *scene, size_t scene_bytes,
    const uint8_t *board, size_t board_bytes)
{
    if (!scene || !board || board_bytes < 0x314U ||
        overlaps(scene, scene_bytes, board, board_bytes))
        return -1;
    int player = t64v_read_be16(board + 0x312);
    int category = t64v_read_be16(board + 0x2e6);
    if (player < 0 || player >= 4 || category < 0 || category >= 3)
        return -1;
    size_t level = 101U + 64U * (unsigned)player + 9U * (unsigned)category;
    if (level + 1U >= scene_bytes)
        return -1;

    /* Both source increments wrap to a byte before their comparisons. */
    uint8_t height = (uint8_t)(scene[level + 1U] + 1U);
    if (height >= 6U) {
        uint8_t next_level = (uint8_t)(scene[level] + 1U);
        scene[level] = next_level < 100U ? next_level : 100U;
        height = 0;
    }
    scene[level + 1U] = height;
    return 0;
}

int t64v_original_board_create_progress_m473(
    const T64VOriginalSetupStateM468 *setup,T64VBoardCreateSlotM472 *slot)
{
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES];
    uint32_t index;
    if(!setup || !slot || overlaps(setup,sizeof(*setup),slot,sizeof(*slot)) ||
       slot->stop_pc!=0x80012B90U || slot->index>=4U ||
       !slot->current_board || slot->active_ordinal>slot->index)return -1;
    index=slot->index;
    memcpy(board,slot->boards[index],sizeof(board));
    if(board[0x314U]!=1U || t64v_read_be16(board+0x2e4U)!=1 ||
       t64v_read_be16(board+0x2e8U)!=t64v_read_be16(setup->scene+6U) ||
       t64v_read_be16(board+0x2e6U)!=(t64v_read_be16(setup->scene+20U)==7?1:
           (t64v_read_be16(setup->scene+20U)==9?2:0)))return -1;
    if(t64v_original_board_progress_m473(board,sizeof(board),
        setup->scene,sizeof(setup->scene))!=0)return -1;
    t64v_write_be16(board+0x338U,0);
    t64v_write_be16(board+0x33aU,0);
    t64v_write_be16(board+0x33eU,0);
    t64v_write_be16(board+0x346U,0);
    t64v_write_be16(board+0x2eaU,0);
    t64v_write_be16(board+0x2ecU,0);
    memcpy(slot->boards[index],board,sizeof(board));
    slot->stop_pc=0x80012BA8U;
    return 0;
}
