#include "t64v_board_stream_m649.h"
#include "t64v_cold_graphics_read_m625.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../romloader/t64v_board_draw_prefix_m631.h"
#include "../../romloader/t64v_board_draw_highlight_m632.h"
#include "../../romloader/t64v_board_draw_pieces_m637.h"
#include "../recovered/scene_bio_panel_m638.h"
#include "../recovered/scene_board_overlay_m639.h"
#include "../recovered/scene_bio_image_m640.h"
#include "../recovered/scene_board_numbers_m641.h"
#include "../recovered/scene_multiplayer_markers_m644.h"
#include "../recovered/scene_board_rank_m645.h"
#include "../recovered/scene_board_wins_m646.h"
#include "../recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
int t64v_board_assets_m649(T64VRom *rom,T64VBoardAssetsM649 *out)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    T64VBoardAssetsM649 a={0};
    if(t64v_text_preview_load(rom,&a.font)||t64v_board_label_text_m642(rom,&a.labels)||
       t64v_board_mode_text_m643(rom,&a.modes)||t64v_board_result_text_m647(rom,&a.result)||
       t64v_secondary_assets_m648(rom,&a.secondary))return -1;
    a.ready=1;*out=a;return 0;
}
typedef struct {uint32_t *words;size_t cap;T64VBoardStreamM649 r;T64VGridDrawM634 *grid;} Stream;
static int append(Stream *s,const uint32_t *words,uint32_t n,uint32_t next)
{
    if(n>s->cap-s->r.word_count||n>UINT32_MAX/4U||s->r.next_cursor>UINT32_MAX-4U*n||
       s->r.next_cursor+4U*n!=next)return -1;
    memcpy(s->words+s->r.word_count,words,4U*n);s->r.word_count+=n;s->r.next_cursor=next;return 0;
}
#define ADD(obj) do{if(append(s,(obj).words,(obj).word_count,(obj).next_cursor))return -1;}while(0)
#define CUR s->r.next_cursor
static int primary(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const T64VGameListsM636 *l,Stream *s,unsigned i,const uint8_t flags[4])
{
    const uint8_t *scene=g->session.frame.setup.scene,*b=g->session.frame.slot.boards[i];
    T64VBoardDrawPrefixM631 prefix;
    if(t64v_board_draw_prefix_m631(rom,scene,360,b,2292,CUR,&prefix))return -1;
    ADD(prefix);
    if(prefix.stop_pc==0x8001bdfcU)return 0;
    T64VBoardHighlightM632 hi;
    if(t64v_board_draw_highlight_m632(rom,scene,360,b,2292,CUR,&hi))return -1;
    ADD(hi);
    T64VBioPanelM638 bio;
    if(t64v_bio_panel_m638(scene,360,b,2292,CUR,&bio))return -1;
    ADD(bio);
    T64VGridDrawM634 *grid=s->grid;
    int rc=t64v_board_grid_scratch_m666(scene,360,b,2292,&l->grid,CUR,grid);
    if(rc)return -1;
    rc=append(s,grid->words,grid->word_count,grid->next_cursor);
    uint32_t setup=grid->last_setup,last=grid->last_list,stop=grid->stop_pc;
    if(rc)return -1;
    if(stop==0x8001a20cU){
        T64VBoardPiecesM637 pieces;
        if(t64v_board_draw_pieces_m637(rom,b,2292,g->session.boot.resources.command_table,CUR,last,setup,&pieces))return -1;
        ADD(pieces);setup=pieces.last_setup;
    }
    T64VBoardOverlayM639 overlay;
    if(t64v_board_overlay_m639(scene,360,b,2292,setup,g->a.resource_guest[0],CUR,&overlay))return -1;
    ADD(overlay);
    T64VBioImageM640 image;
    if(t64v_bio_image_m640(scene,360,b,2292,t64v_cold_graphics_read32_m625,(void *)g,CUR,&image))return -1;
    ADD(image);
    T64VBoardNumbersM641 num;
    if(t64v_board_numbers_scratch_m649(b,2292,t64v_cold_graphics_read32_m625,(void *)g,s->r.scratch,CUR,&num,s->r.scratch))return -1;
    ADD(num);
    T64VBoardLabelsM642 labels;
    if(t64v_board_labels_m642(b,2292,&a->labels,&a->font,g->c_data.large_table,CUR,&labels))return -1;
    ADD(labels);
    T64VBoardModeLabelM643 mode;
    if(t64v_board_mode_label_m643(scene,360,b,2292,&a->modes,&a->font,g->c_data.large_table,s->r.scratch,CUR,&mode))return -1;
    ADD(mode.commands);memcpy(s->r.scratch,mode.scratch,32);
    T64VMultiplayerMarkersM644 markers;
    if(t64v_multiplayer_markers_m644(scene,360,b,2292,flags,g->a_data.command_table,CUR,&markers))return -1;
    ADD(markers);
    T64VBoardRankM645 rank;
    if(t64v_board_rank_m645(b,2292,t64v_cold_graphics_read32_m625,(void *)g,CUR,&rank))return -1;
    ADD(rank);
    T64VBoardWinsM646 wins;
    if(t64v_board_wins_m646(scene,360,b,2292,g->a.resource_guest[5],CUR,s->words+s->r.word_count,s->cap-s->r.word_count,&wins))return -1;
    s->r.word_count+=wins.word_count;CUR=wins.next_cursor;
    T64VBoardModeLabelM643 result;
    if(t64v_board_result_m647(scene,360,b,2292,&a->result,&a->font,g->c_data.large_table,g->tail_data.rgba_table,s->r.scratch,CUR,&result))return -1;
    ADD(result.commands);memcpy(s->r.scratch,result.scratch,32);return 0;
}
static int stream(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t cursor,uint32_t *words,size_t capacity,T64VBoardStreamM649 *out,int disposable,T64VGridDrawM634 *grid)
{
    if(!rom||!rom->fully_verified||!capacity||capacity>UINT32_MAX/4U||(cursor&7U))return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{g,sizeof(*g)},{a,sizeof(*a)},
        {initial,32},{words,capacity*4U},{out,sizeof(*out)},{grid,grid?sizeof(*grid):0}};
    if(!t64v_board_buffers_disjoint(rr,8)||!a->ready||g->hook_mask!=15||g->session.state<2||g->session.state>3)return -1;
    const uint8_t *scene=g->session.frame.setup.scene;
    int phase=t64v_read_be16(scene+20);
    if(phase!=5&&phase!=7&&phase!=9)return -1;
    T64VGameListsM636 lists;if(t64v_game_lists_m636(g,&lists))return -1;
    /* Bound the staging allocation by the maximum possible native output,
       even if caller offers more. Win-count stage has no synthetic cap. */
    size_t max=4U*(16384U+16U+6U*32767U)+2U;
    Stream stage={.cap=capacity<max?capacity:max,.r={.next_cursor=cursor}},*s=&stage;
    s->words=disposable?words:malloc(s->cap*4U);if(!s->words)return -1;
    s->grid=grid?grid:malloc(sizeof(*s->grid));if(!s->grid){if(!disposable)free(s->words);return -1;}
    memcpy(s->r.scratch,initial,32);int rc=-1;
    if(t64v_read_be16(scene+28)==11){
        const uint32_t prefix[]={0x06000000U,g->b_data.table[3]};
        if(cursor>UINT32_MAX-8||append(s,prefix,2,cursor+8))goto done;
    }
    uint8_t flags[4];for(unsigned i=0;i<4;i++)flags[i]=g->session.frame.slot.boards[i][810];
    for(unsigned i=0;i<4;i++){
        if(primary(rom,g,a,&lists,s,i,flags))goto done;
        s->r.primary_end[i]=CUR;
    }
    for(unsigned i=0;i<4;i++){
        T64VSecondaryDrawM648 secondary;
        if(t64v_secondary_board_m648(g->session.frame.slot.boards[i],2292,&a->secondary,&g->textures,g->atlas_data.table,CUR,&secondary)||
            append(s,secondary.words,secondary.word_count,secondary.next_cursor))goto done;
        s->r.secondary_end[i]=CUR;
    }
    if(!disposable)memcpy(words,s->words,s->r.word_count*4U);
    *out=s->r;rc=0;
done:if(!grid)free(s->grid);if(!disposable)free(s->words);return rc;
}

int t64v_board_stream_m649(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t cursor,uint32_t *words,size_t capacity,T64VBoardStreamM649 *out)
{
    return stream(rom,g,a,initial,cursor,words,capacity,out,0,NULL);
}
int t64v_board_stream_scratch_m666(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t cursor,uint32_t *words,size_t capacity,T64VBoardStreamM649 *out)
{
    return stream(rom,g,a,initial,cursor,words,capacity,out,1,NULL);
}

int t64v_board_stream_workspace_m669(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t cursor,uint32_t *words,size_t capacity,T64VBoardStreamM649 *out,T64VGridDrawM634 *grid)
{
    if(!grid)return -1;
    return stream(rom,g,a,initial,cursor,words,capacity,out,1,grid);
}
