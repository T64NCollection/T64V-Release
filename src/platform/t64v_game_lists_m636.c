#include "t64v_game_lists_m636.h"
#include "t64v_cold_graphics_read_m625.h"
#include "../../romloader/t64v_board_buffers_internal.h"
int t64v_game_lists_m636(const T64VColdGraphicsM623 *g,T64VGameListsM636 *out)
{
    const T64VBoardBuffer r[]={{g,sizeof(*g)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2)||g->hook_mask!=15)return -1;
    T64VGameListsM636 n={0};
    uint32_t table[44];
    for(unsigned i=0;i<44;i++){
        if(t64v_cold_graphics_read32_m625((void *)g,0x800de808U+4*i,&table[i])||
           table[i]!=g->session.boot.resources.command_base+(2*(i%22)+i/22)*56U)return -1;
    }
    for(unsigned k=1;k<16;k++){
        n.grid.normal[k]=table[2*k-1];
        if(k<=11)n.grid.alternate[k]=table[21+2*k];
    }
    n.grid.alternate[0]=table[21];
    for(unsigned k=0;k<22;k++){n.active[k]=table[2*k];n.preview[k]=table[1+2*k];}
    *out=n;return 0;
}
