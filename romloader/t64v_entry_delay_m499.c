#include "t64v_entry_delay_m499.h"
#include "t64v_piece_step_internal.h"
#include "t64v_state5_row_rom.h"
#include "../src/recovered/board_state6_result.h"
#include "../src/recovered/board_state7_countdown.h"
#define H(o) t64v_read_be16(b+(o))
#define W(o,v) t64v_write_be16(b+(o),(v))
int t64v_rom_entry_delay_m499(T64VRom *rom,uint8_t *b,int16_t players,
    int16_t predicate_scene,uint16_t *mask,uint32_t *event)
{
    int16_t state,mode,stage,amount;int rc;
    if(!rom || !b || !mask || !event)return -1;
    state=H(0x318);
    if((state!=4 && state!=5 && state!=6 && state!=7) || H(0x31a)!=state)return -1;
    rc=t64v_rom_piece_step_internal(rom,b,0,event);if(rc)return rc;
    if(state==5){
        int16_t pending;
        rc=t64v_rom_state5_after_step(rom,b,&pending);if(rc)return rc;
    }else if(state==6){
        if(t64v_original_state6_with_scan(b,predicate_scene,mask)==INT16_MIN)return -1;
    }else if(state==7){
        t64v_original_board_state7_after_step(b);
    }else{
        W(0x2f4,0);mode=H(0x2e8);
        if(mode==3){
            if(H(0x32e)!=H(0x2f2)){
                W(0x2f2,H(0x32e));W(0x2ec,(int16_t)(uint16_t)((uint16_t)H(0x2ec)+1U));
                if(H(0x2ec)>=6)W(0x2ec,0);
                W(0x2ea,0);
            }
            stage=H(0x2ec);
            if((stage==0 && H(0x2ea)>=6) || (stage==2 && H(0x2ea)>=16) || (stage==4 && H(0x2ea)>=12)){
                W(0x2f4,1);W(0x2ea,0);
            }
        }else if(players>=2 && H(0x304)){
            amount=H(0x304);if(amount>=5)amount=4;
            W(0x304,(int16_t)(uint16_t)(H(0x304)-amount));W(0x2f4,amount);
        }
        if(H(0x2f4)){W(0x31a,5);*event|=0x1000U;}
        else W(0x31a,6);
    }
    return 0;
}
#undef H
#undef W
