#include "full_rows.h"

int32_t t64v_mark_full_rows(const T64VFullRowScanner *board,
                            int32_t start,int32_t end) {
    int32_t any=0;
    for(int32_t row=start;row<end;row++) {
        int32_t x=0;
        for(;x<board->width;x++) {
            if(board->occupied[row*20+x]==0)break;
        }
        if(x>=board->width) {
            any=1;
            board->row_marks[row]=1;
        }
    }
    return any;
}
