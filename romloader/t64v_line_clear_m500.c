#include "t64v_line_clear_m500.h"
#include "t64v_piece_step_internal.h"
#include "t64v_postclear_resume_bridge.h"
#include "../src/recovered/line_blink.h"
#include "../src/recovered/cleared_cells.h"
#include "../src/recovered/line_progress_commit.h"
#include "../src/recovered/score_award_commit_m408.h"
#include "../src/recovered/score_global_status_notify_m409.h"
#include "../src/recovered/board_reflow.h"
#include "../src/recovered/postclear_reset.h"
#include "../src/recovered/postclear_animation.h"
#define H(o) t64v_read_be16(b+(o))
#define W(o,v) t64v_write_be16(b+(o),(v))
/* Verify the actual original encodings before unchecked native
 * cell helpers. A split quad is two independent 30/C0 pairs.
 * Every nonzero special cell must belong to a complete group. */
static int geometry(const uint8_t *b,int w,int h)
{
    const uint8_t *g=b+0x378;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        uint8_t c=g[y*20+x],color=c&15U,type=c&0xf0U;
        int top=y,left=x;
        if(!type)continue;
        if(!color)return -1;
        if(type==0x30U || type==0xc0U){
            top=y-(type==0xc0U);
            if(top<0 || top+1>=h || g[top*20+x]!=(color|0x30U) ||
               g[(top+1)*20+x]!=(color|0xc0U))return -1;
            continue;
        }
        if(type!=0x10U && type!=0x20U && type!=0x40U && type!=0x80U)return -1;
        if(type==0x20U || type==0x80U)left--;
        if(type==0x40U || type==0x80U)top--;
        if(top<0 || top+1>=h || left<0 || left+1>=w ||
           g[top*20+left]!=(color|0x10U) || g[top*20+left+1]!=(color|0x20U) ||
           g[(top+1)*20+left]!=(color|0x40U) || g[(top+1)*20+left+1]!=(color|0x80U))return -1;
    }
    return 0;
}
static int clear_mask_safe(const uint8_t *b,int w,int h)
{
    /* Original marked cleanup can write the next column when
     * the corresponding +A4 bit is set. Check that extent,
     * including split vertical pairs and last-column cases. */
    for(int y=0;y<h;y++)if(b[0x8c8+y]){
        uint32_t mask=t64v_read_be32(b+0xa4+4*y);
        for(int x=0;x<w;x++){
            unsigned type=b[0x378+20*y+x]&0x50U;
            if((type==0x10U || type==0x40U) && (mask&(UINT32_C(1)<<x))){
                if(x+1>=w)return -1;
                x++;
            }
        }
    }
    return 0;
}
int t64v_rom_line_clear_m500(T64VRom *rom,uint8_t *b,uint8_t scene[360],uint32_t *event,T64VBoardStartAudioM481 *audio)
{
    int16_t state,width,height,timer,players;int rc,notify;
    uint32_t completed;int active;
    if(!rom || !b || !scene || !event)return -1;
    state=H(0x318);width=H(0x374);height=H(0x376);
    if((state!=2 && state!=3) || H(0x31a)!=state ||
       width<1 || width>20 || height<1 || height>32 || geometry(b,width,height))return -1;
    if(state==2){
        W(0x340,(int16_t)(uint16_t)(H(0x340)-1));
        t64v_original_line_blink(b);
        rc=t64v_rom_piece_step_internal(rom,b,0,event);if(rc)return rc;
        if(H(0x340)<=0){W(0x31a,3);W(0x340,10);}
        return 0;
    }
    if(H(0x340)==10){
        if(clear_mask_safe(b,width,height))return -1;
        t64v_original_clear_marked_cells(b);
        if(geometry(b,width,height))return -1;
        t64v_original_commit_line_progress(b);
        players=t64v_read_be16(scene+4);
        if(players<2 && ((uint16_t)H(0x2e8)&1U)){
            int32_t off=0x5f+64*(int32_t)H(0x312)+9*(int32_t)H(0x2e6)+3*(int32_t)H(0x2e8);
            /* Do not permit arbitrary source global writes. */
            if(off<0x5f || off>=360)return -1;
            scene[off]=(uint8_t)H(0x32e);
        }
        if(t64v_original_score_award_commit_m408(b,players,event,&notify)!=1)return -1;
        if(notify){
            if(!audio || t64v_original_score_global_status_notify_m409(audio->limit,
                &audio->records[0][0],sizeof(audio->records))<0)return -1;
        }
    }
    rc=t64v_rom_piece_step_internal(rom,b,0,event);if(rc)return rc;
    W(0x340,(int16_t)(uint16_t)(H(0x340)-1));timer=H(0x340);
    if(timer>0)return 0;
    if(!timer){
        t64v_original_board_reflow(b);
        if(geometry(b,width,height))return -1;
        t64v_original_reset_marked_rows(b);
    }
    active=t64v_original_postclear_animation(b,&completed);
    return t64v_postclear_resume_from_rom(rom,b,event,active,completed);
}
#undef H
#undef W
