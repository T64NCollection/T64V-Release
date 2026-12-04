#include "t64v_outer_setup_m513.h"
#include "t64v_attract_request_internal.h"
#include "t64v_board_active_normal_internal.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_pad_feed_m551_internal.h"
#include "t64v_menu_geometry_internal.h"
#include "t64v_join_setup_internal.h"
#include "../src/recovered/scene4_original_common_tail.h"
#include "../src/recovered/scene_input_aggregate.h"
#include "../src/recovered/scene_input_clear.h"
#include "../src/recovered/scene_prepare_pattern.h"
#include "../src/recovered/scene_state6810_full.h"
#include "../src/recovered/scene_mode3_ready_m467.h"
#include "../src/recovered/scene4_original_phase_bridge.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    T64VRom *rom;
    T64VOriginalSetupStateM468 *setup;
    T64VOuterSetupM513 report;
    int error;
    int stage_one;
    T64VBoardCreateSlotM472 *join_slot;
} SetupMenu;

static int clear_pads(SetupMenu *menu)
{
    ++menu->report.input_clears;
    return t64v_original_four_slot_input_clear(menu->setup->input, 15);
}

static void select_controller(T64VOriginalSetupStateM468 *setup, uint32_t mask)
{
    int32_t selected = t64v_original_first_matching_controller(setup->input, mask);
    t64v_write_be16(setup->scene + 62, (int16_t)selected);
}

/* DE88 applies both direction bits before it masks the result to one bit.
 * The original compares the actual sum of the four input halfwords to 1. */
static void move_selection(SetupMenu *menu, uint8_t *choice, uint32_t flags, uint32_t connected)
{
    int before = t64v_read_be16(choice);
    int selected = before + ((flags & 0x400U) != 0) - ((flags & 0x800U) != 0);
    if (flags & 0xC00U)
        select_controller(menu->setup, 0xC00U);
    selected = connected == 1U ? 0 : (int)((unsigned)selected & 1U);
    t64v_write_be16(choice, (int16_t)selected);
    if (before != selected)
        menu->setup->event |= 0x400U;
    menu->report.action = T64V_OUTER_SETUP_SELECT;
}

static int highlight(SetupMenu *menu, T64VOriginal6810Args args)
{
    T64VOriginalResourceNonemptyTail metrics;
    T64VScene4CommonTail g = {0};
    uint8_t *record = menu->setup->scene + 72;
    int rc = t64v_menu_record_metrics(menu->rom, args.a1, menu->stage_one ? 4U : 3U, args.a2, &metrics);
    if (rc) return rc;
    rc = t64v_original_scene4_common_tail_postlookup(&g, metrics.word1, metrics.word0, args.a3);
    if (rc) return rc;
    t64v_write_be16(record, g.f0);
    t64v_write_be16(record + 2, g.f2);
    t64v_write_be16(record + 4, g.f4);
    t64v_write_be16(record + 6, g.f6);
    t64v_write_be16(record + 8, g.f8);
    t64v_write_be16(record + 10, g.f10);
    t64v_write_be16(record + 12, g.f12);
    record[22] = g.f22;
    record[23] = g.f23;
    record[24] = g.f24;
    return 0;
}

static void leave_setup(SetupMenu *menu, int by_button)
{
    uint8_t *scene = menu->setup->scene;
    menu->error = clear_pads(menu);
    if (by_button)
        select_controller(menu->setup, 0x4000U);
    if (t64v_read_be16(scene + 42) > 0) {
        t64v_write_be16(scene + 44, t64v_read_be16(scene + 42)-1);
        t64v_write_be16(scene + 8, 1800);
        menu->setup->event |= 0x40U;
        menu->report.action = by_button ? T64V_OUTER_SETUP_CANCEL : T64V_OUTER_SETUP_TIMEOUT;
        return;
    }
    /* DC08 calls D104 when stage zero is cancelled or times out. */
    t64v_write_be16(scene + 24, 4);
    t64v_write_be16(scene + 8, 1800);
    menu->setup->event |= 0x40U;
    menu->report.action = by_button ? T64V_OUTER_SETUP_CANCEL : T64V_OUTER_SETUP_TIMEOUT;
}

/* 1EBE4..1F260. All live physical slots participate,
 * regardless of the previous match's active board status. */
static int join_clear(SetupMenu *m,unsigned port,unsigned mask)
{
    ++m->report.input_clears;
    return t64v_original_one_slot_input_clear(m->setup->input,mask,port);
}
static int word_at(T64VRom *rom,uint32_t address,uint32_t *word)
{
    uint8_t b[4];
    if(address<0x80000400U || address>0x8004E3ACU || (address&3U))return T64V_ROM_ERR_BOUND;
    int rc=t64v_rom_read(rom,address-0x7ffff400U,b,4);
    if(!rc)*word=t64v_read_be32(b);
    return rc;
}
static int join_geometry(SetupMenu *m,unsigned port,uint8_t *record,unsigned flags)
{
    uint32_t labels,lists,table;uint8_t label[8];
    unsigned row=record[62];
    int rc;
    if(row>1)return T64V_ROM_ERR_BOUND;
    rc=word_at(m->rom,0x80047268U+4U*port,&labels);if(rc)return rc;
    rc=word_at(m->rom,0x80047C68U+4U*port,&lists);if(rc)return rc;
    rc=word_at(m->rom,lists+4U*row,&table);if(rc)return rc;
    if(labels<0x80000400U || labels>0x8004E380U)return T64V_ROM_ERR_BOUND;
    rc=t64v_rom_read(m->rom,labels-0x7ffff400U+16U*row,label,8);if(rc)return rc;
    T64VOriginalResourceNonemptyTail metrics;
    rc=t64v_menu_record_metrics(m->rom,table,row?6U:31U,
        record[t64v_join_level_offset(m->setup->scene)+row],&metrics);
    if(rc)return rc;
    uint32_t pos=metrics.word0,extent=metrics.word1;
    int x=(int)((pos>>16)&0x7fffU),y=(int)(pos&0x7fffU);
    int w=(int)((extent>>16)&0x7fffU),h=(int)(extent&0x7fffU);
    t64v_write_be16(record,1);
    t64v_write_be16(record+2,x-1);t64v_write_be16(record+4,y-1);
    t64v_write_be16(record+6,w+2);t64v_write_be16(record+8,h+2);
    t64v_write_be16(record+10,t64v_read_be16(label+4)-13);
    t64v_write_be16(record+12,t64v_read_be16(label+6)+2);
    t64v_write_be16(record+14,x-10);t64v_write_be16(record+16,y+2);
    t64v_write_be16(record+18,x+w+4);t64v_write_be16(record+20,y+2);
    record[22]=1;record[23]=(uint8_t)(flags&3U);record[24]=1;record[25]=1;
    return 0;
}
static int join_players(SetupMenu *m)
{
    uint8_t *s=m->setup->scene,*pads=m->setup->input;
    T64VBoardCreateSlotM472 *q=m->join_slot;
    unsigned mask=(uint16_t)t64v_read_be16(s+64),flags[4],count=0,ready=0,combined=0;
    if(!t64v_join_setup_selected(s) || mask>15U)return T64V_ROM_ERR_BOUND;
    const unsigned level_offset=t64v_join_level_offset(s);
    const unsigned capacity=t64v_read_be16(s+40)==2?2U:4U;
    m->report.action=T64V_OUTER_SETUP_JOIN_UPDATE;
    /* Original connection scan and per-board edge latch. */
    for(unsigned i=0;i<4;i++){
        uint8_t *r=s+72+64*i,*p=pads+16*i;
        if(!t64v_read_be16(p)){
            mask&=~(1U<<i);r[62]=r[63]=0;flags[i]=0;
        }else{
            flags[i]=(uint16_t)t64v_read_be16(p+6)|(uint16_t)t64v_read_be16(p+10);
            if(flags[i]&0x9000U)flags[i]&=~0x4000U;
            if(!(mask&(1U<<i)))r[63]=1;
        }
    }
    /* Joined B: unready first, otherwise leave. */
    for(unsigned i=0;i<4;i++)if((mask&(1U<<i)) && (flags[i]&0x4000U)){
        uint8_t *r=s+72+64*i;flags[i]=0;
        if(r[63]&4U)r[63]&=~4U;
        else {r[63]=1;mask&=~(1U<<i);}
        if(join_clear(m,i,15))return -1;
        m->setup->event|=0x40U;
    }
    /* Preserve existing seats and offer any vacancies in port order. */
    for(unsigned bits=mask;bits;bits&=bits-1U)count++;
    if(count>capacity)return T64V_ROM_ERR_BOUND;
    /* A/Start joins or readies. A takes precedence over B in the
     * original latch pass. Joining never also readies in that pass. */
    for(unsigned i=0;i<4;i++)if(flags[i]&0x9000U){
        uint8_t *r=s+72+64*i;
        if(!(mask&(1U<<i))){
            flags[i]=0;
            if(join_clear(m,i,15))return -1;
            if(count==capacity)continue;
            mask|=1U<<i;r[62]=0;r[63]|=2U;count++;
            m->setup->event|=0x800U;
        }else if(!(r[63]&4U)){
            flags[i]=0;r[63]|=4U;m->setup->event|=0x800U;
        }
    }
    t64v_write_be16(s+64,(int16_t)mask);
    for(unsigned i=0;i<4;i++){
        t64v_write_be16(q->boards[i]+0x322,(int16_t)flags[i]);
        combined|=flags[i];
    }
    if(!count && (combined&0x4000U)){leave_setup(m,0);m->report.action=T64V_OUTER_SETUP_CANCEL;return m->error;}
    if(count>=2){
        for(unsigned i=0;i<4;i++){
            uint8_t *r=s+72+64*i;
            if(mask&(1U<<i)){
                if(r[63]&4U)ready++;
                r[63]&=7U;
            }else if(capacity==2U && t64v_read_be16(pads+16*i)){
                r[63]=11U; /* Both Bio seats are in use. */
            }else r[63]&=7U;
        }
        if(ready==count){
            t64v_write_be16(s+24,t64v_read_be16(s+20)-1);
            t64v_write_be16(s+28,0);t64v_write_be16(s+30,0);
            m->report.action=T64V_OUTER_SETUP_JOIN_START;
        }
    }
    for(unsigned i=0;i<4;i++)if(mask&(1U<<i)){
        uint8_t *r=s+72+64*i;
        if((r[63]&4U) || !(r[63]&2U))continue;
        unsigned f=flags[i];
        if(f&0x300U){
            if(join_clear(m,i,12))return -1;
            r[62]&=1U;
            unsigned row=r[62],n=row?6U:31U,old=r[level_offset+row],v=old;
            if(old>=n)return T64V_ROM_ERR_BOUND;
            if(f&0x100U)v++;
            if(v>=n)v=0;
            if(f&0x200U)v=v?v-1U:n-1U;
            r[level_offset+row]=(uint8_t)v;
            if(v!=old)m->setup->event|=0x4000U;
        }else if(f&0xc00U){
            if(join_clear(m,i,3))return -1;
            unsigned old=r[62];
            r[62]=(uint8_t)((old-((f&0x400U)!=0)+((f&0x800U)!=0))&1U);
            if(r[62]!=old)m->setup->event|=0x400U;
        }
        int rc=join_geometry(m,i,r,i);if(rc)return rc;
    }
    return 0;
}

/* Original 1E0DC settings. Category1 (Giga) has two/three rows;
 * its A/C row1 indexes list2 and value byte2, not list1. */
static int settings(SetupMenu *m,uint32_t flags)
{
    uint8_t *s=m->setup->scene;
    unsigned port=(unsigned)t64v_read_be16(s+62),cat=(unsigned)t64v_read_be16(s+40);
    if(port>3 || cat>2)return T64V_ROM_ERR_BOUND;
    unsigned type=(unsigned)t64v_read_be16(s+52+2*cat);
    if(type>2)return T64V_ROM_ERR_BOUND;
    uint8_t *r=s+72+64*port,*values=r+26+9*cat+3*type;
    unsigned rows=1U+(cat==1)+(type==1),row=r[62];
    const unsigned counts[]={31,6,7};
    if(row>=rows)return T64V_ROM_ERR_BOUND;
    if(flags&0x300U){
        ++m->report.input_clears;
        if(t64v_original_four_slot_input_clear(m->setup->input,12U))return -1;
        unsigned list=(cat==1 && !(type&1U))?2U*row:row;
        unsigned old=values[list],v=old,n=counts[list];
        if(old>=n)return T64V_ROM_ERR_BOUND;
        if(flags&0x100U)++v;
        if(v>=n)v=0;
        if(flags&0x200U)v=v?v-1U:n-1U;
        values[list]=(uint8_t)v;
        if(old!=v)m->setup->event|=0x4000U;
    }else if(flags&0xc00U){
        ++m->report.input_clears;
        if(t64v_original_four_slot_input_clear(m->setup->input,3U))return -1;
        unsigned old=row;
        if(flags&0x800U)row=row?row-1U:rows-1U;
        if(flags&0x400U)++row;
        if(row>=rows)row=0;
        r[62]=(uint8_t)row;
        if(old!=row)m->setup->event|=0x400U;
    }
    uint32_t table;uint8_t label[8];
    uint32_t labels=cat==1?(type==1?0x80046E68U:0x80046E38U):
        (type==1?0x80046E08U:0x80046DE8U);
    unsigned list=(cat==1 && !(type&1U))?2U*row:row;
    int rc=t64v_rom_read(m->rom,labels-0x7ffff400U+16U*row,label,8);if(rc)return rc;
    rc=word_at(m->rom,0x80047198U+4U*list,&table);if(rc)return rc;
    T64VOriginalResourceNonemptyTail metrics;
    rc=t64v_menu_record_metrics(m->rom,table,counts[list],values[list],&metrics);if(rc)return rc;
    int x=(int)((metrics.word0>>16)&0x7fffU),y=(int)(metrics.word0&0x7fffU);
    int w=(int)((metrics.word1>>16)&0x7fffU),h=(int)(metrics.word1&0x7fffU);
    t64v_write_be16(r,1);t64v_write_be16(r+2,x-1);t64v_write_be16(r+4,y-1);
    t64v_write_be16(r+6,w+2);t64v_write_be16(r+8,h+2);
    t64v_write_be16(r+10,t64v_read_be16(label+4)-13);t64v_write_be16(r+12,t64v_read_be16(label+6)+2);
    t64v_write_be16(r+14,x-10);t64v_write_be16(r+16,y+2);
    t64v_write_be16(r+18,x+w+4);t64v_write_be16(r+20,y+2);
    r[22]=1;r[23]=(uint8_t)port;r[24]=1;r[25]=1;
    m->report.action=T64V_OUTER_SETUP_SELECT;return 0;
}
static int ready_move(SetupMenu *m,uint32_t flags)
{
    uint8_t *s=m->setup->scene;
    int old=t64v_read_be16(s+38),v=old;
    if(old<0 || old>5)return T64V_ROM_ERR_BOUND;
    if(flags&0x300U){
        ++m->report.input_clears;
        if(t64v_original_four_slot_input_clear(m->setup->input,12U))return -1;
        if(flags&0x100U)v^=1;
        if(flags&0x200U)v^=1;
        if(v&4)old=v; /* original comparison suppresses this event */
    }else if(flags&0xc00U){
        ++m->report.input_clears;
        if(t64v_original_four_slot_input_clear(m->setup->input,3U))return -1;
        if(flags&0x400U)v+=2;
        if(v>=6)v-=6;
        if(flags&0x800U)v-=2;
        if(v<0)v+=6;
    }
    t64v_write_be16(s+38,v);
    if(v!=old)m->setup->event|=0x400U;
    m->report.action=T64V_OUTER_SETUP_SELECT;return 0;
}

static void callback(void *context, int stage, int kind, T64VOriginalScene6810Entry *live,
    T64VOriginal6810Args args)
{
    SetupMenu *menu = context;
    T64VOriginalSetupStateM468 *setup = menu->setup;
    uint8_t *scene = setup->scene;
    if (menu->error) return;
    /* M31/M32 own the first 128 scene bytes. The four player records and
     * controller-clear routine need the full 360- and 64-byte backing. */
    memcpy(scene, live->scene_ram, sizeof(live->scene_ram));
    setup->event = live->global_event;
    int index = t64v_read_be16(scene + 40);
    uint8_t *choice = scene + 46 + 2 * index; /* 0..2 checked at dispatch. */
    if (stage == T64V_6810_STAGE_ENTRY) {
        switch (kind) {
        case T64V_SCENE6810_ENTRY_PREPARE:
            menu->error = t64v_original_scene_prepare_pattern(setup->prepare_control,
                setup->prepare_masks, setup->prepare_output);
            break;
        case T64V_SCENE6810_ENTRY_INITIALIZE: {
            int changed = t64v_original_setup_initialize_m468(scene, sizeof(setup->scene));
            if (changed < 0) menu->error = changed;
            else menu->report.clamped_triplets = (uint32_t)changed;
            break;
        }
        case T64V_SCENE6810_ENTRY_NEGATIVE_WAIT:
            leave_setup(menu, 0);
            break;
        default:
            menu->error = T64V_ROM_ERR_PARAM;
        }
    } else {
        switch (kind) {
        case T64V_6810_DS_INPUT_REFRESH:
            for (unsigned i = 0; i < 4; ++i)
                scene[134 + 64 * i] = 0;
            break;
        case T64V_6810_DS_INPUT_IDLE0:
            move_selection(menu, choice, args.a1, args.a2);
            break;
        case T64V_6810_DS_INPUT_ACTIVE0:
            t64v_write_be16(scene + 64, 0);
            menu->error = clear_pads(menu);
            t64v_write_be16(scene + 44, 1);
            select_controller(setup, 0x9000U);
            if (t64v_read_be16(choice) == 0)
                t64v_write_be16(scene + 64, (int16_t)(1U << t64v_read_be16(scene + 62)));
            setup->event |= 0x800U;
            menu->report.action = T64V_OUTER_SETUP_CONFIRM;
            break;
        case T64V_6810_DS_NEGATIVE_WAIT:
            leave_setup(menu, menu->stage_one<2);
            menu->report.action=T64V_OUTER_SETUP_CANCEL;
            break;
        case T64V_6810_DS_INPUT_IDLE1: {
            uint8_t *type = scene + 52 + 2 * index;
            int old = t64v_read_be16(type), selected = old;
            if (args.a1 & 0x800U) --selected;
            if (selected < 0) selected = 2;
            if (args.a1 & 0x400U) ++selected;
            if (selected > 2) selected = 0;
            t64v_write_be16(type, (int16_t)selected);
            if (old != selected) setup->event |= 0x400U;
            menu->report.action = T64V_OUTER_SETUP_SELECT;
            break;
        }
        case T64V_6810_DS_INPUT_ACTIVE1:
            menu->error = clear_pads(menu);
            t64v_write_be16(scene + 44, 2);
            t64v_write_be16(scene + 6, t64v_read_be16(scene + 52 + 2 * index) + 1);
            setup->event |= 0x800U;
            menu->report.action = T64V_OUTER_SETUP_CONFIRM;
            break;
        case T64V_6810_DS_STATE1_NONZERO:
            /* 1FF4C JAL 1EBE4. No joining callback body is simulated.
             * The outer common-completion helper has no writes when
             * phase==desired, checked at entry. */
            if(menu->join_slot){menu->error=join_players(menu);break;}
            menu->report.action = T64V_OUTER_SETUP_JOIN_ENTRY;
            menu->report.next_pc = 0x8001EBE4U;
            break;
        case T64V_6810_DS_INPUT_IDLE2:
            menu->error=settings(menu,args.a1);break;
        case T64V_6810_DS_INPUT_ACTIVE2:
            menu->error=clear_pads(menu);
            t64v_write_be16(scene+44,3);setup->event|=0x800U;
            menu->report.action=T64V_OUTER_SETUP_CONFIRM;break;
        case T64V_6810_DS_INPUT_IDLE3:
            menu->error=ready_move(menu,args.a1);break;
        case T64V_6810_DS_INPUT_ACTIVE3: {
            T64VOriginalScene4PhaseBridge phase={t64v_read_be16(scene+20),t64v_read_be16(scene+24),
                t64v_read_be16(scene+28),t64v_read_be16(scene+30)};
            menu->error=t64v_original_scene4_phase_bridge(&phase);
            t64v_write_be16(scene+24,phase.destination_field24);
            t64v_write_be16(scene+28,phase.field28);t64v_write_be16(scene+30,phase.field30);
            menu->report.action=T64V_OUTER_SETUP_SINGLE_START;break;
        }
        case T64V_6810_DS_FINISH3: {
            T64VOriginalStage3FinishM467 result;
            menu->error=t64v_original_stage3_finish_m467(scene,360,&result);break;
        }
        case T64V_6810_DS_ADVANCE:
            menu->error = highlight(menu, args);
            break;
        case T64V_6810_DS_TRANSITION:
            menu->error = clear_pads(menu);
            break;
        default:
            menu->error = T64V_ROM_ERR_PARAM;
        }
    }
    memcpy(live->scene_ram, scene, sizeof(live->scene_ram));
    memcpy(live->runtime_input, setup->input, sizeof(live->runtime_input));
    live->global_event = setup->event;
}

static int body(T64VRom *rom, T64VOriginalSetupStateM468 *setup,
    uint32_t flags, uint32_t connected, T64VOuterSetupM513 *report, int stage_one, T64VBoardCreateSlotM472 *join_slot,int cold,int switch_join)
{
    if (!rom || !setup || !report) return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer buffers[] = {
        {rom, sizeof(*rom)}, {rom->cache, rom->cache_size},
        {setup, sizeof(*setup)}, {report, sizeof(*report)}
    };
    if (!t64v_board_buffers_disjoint(buffers, sizeof(buffers)/sizeof(buffers[0])))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified) return T64V_ROM_ERR_REVISION;
    const uint8_t *scene = setup->scene;
    int index = t64v_read_be16(scene + 40);
    T64VOriginalSceneInputAggregate input;
    int phase=t64v_read_be16(scene+20),previous=t64v_read_be16(scene+18);
    int cold_ok=cold && index>=0&&index<=2&&phase==6+2*index&&
        (previous==phase||(previous==4&&stage_one==0)) &&
        t64v_read_be16(scene+24)==phase&&!t64v_read_be16(scene+4)&&
        !t64v_read_be16(scene+28)&&!t64v_read_be16(scene+30)&&
        !t64v_read_be16(scene+32)&&!t64v_read_be16(scene+70)&&!scene[329];
    if (!(cold?cold_ok:t64v_board_postmatch_setup_scene(scene)) || t64v_read_be16(scene + 44) != stage_one ||
        t64v_read_be16(scene + 20) != t64v_read_be16(scene + 22) || index < 0 || index > 2 ||
        t64v_original_scene_input_aggregate(setup->input, &input) ||
        input.flags_or != flags || input.counters_sum != connected)
        return T64V_ROM_ERR_PARAM;
    if (stage_one) {
        int choice = t64v_read_be16(scene + 46 + 2 * index);
        int owner = t64v_read_be16(scene + 62);
        int type = t64v_read_be16(scene + 52 + 2 * index);
        if (choice < 0 || choice > 1 || owner < 0 || owner > 3 ||
            type < 0 || type > 2 || (choice == 0 &&
            t64v_read_be16(scene + 64) != (int)(1U << owner)))
            return T64V_ROM_ERR_PARAM;
    }

    if(stage_one>=2 && (t64v_read_be16(scene+20)!=6+2*index ||
        t64v_read_be16(scene+46+2*index)!=0 ||
        t64v_read_be16(scene+6)!=t64v_read_be16(scene+52+2*index)+1))
        return T64V_ROM_ERR_BOUND;
    if(t64v_read_be16(scene+4)==1 && (join_slot || (stage_one && t64v_read_be16(scene+46+2*index)!=0)) &&
       !(switch_join&&join_slot&&stage_one==1))
        return T64V_ROM_ERR_BOUND;
    if(join_slot && !t64v_join_setup_selected(scene))return T64V_ROM_ERR_BOUND;
    T64VOriginalSetupStateM468 staged = *setup;
    SetupMenu menu = {.rom = rom, .setup = &staged, .stage_one = stage_one, .join_slot = join_slot};
    T64VOriginalScene6810Entry live = {.global_event = staged.event};
    memcpy(live.scene_ram, scene, sizeof(live.scene_ram));
    memcpy(live.runtime_input, staged.input, sizeof(live.runtime_input));
    int calls = t64v_original_scene6810_full(&live, flags, (int32_t)connected, callback, &menu);
    if (menu.error) return menu.error;
    if (calls < 0 || !menu.report.action) return T64V_ROM_ERR_PARAM;
    memcpy(staged.scene, live.scene_ram, sizeof(live.scene_ram));
    staged.event = live.global_event;
    *setup = staged;
    *report = menu.report;
    return 0;
}

static int outer_tail_m564(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *next,T64VOuterSetupM513 *result,T64VPadFeedM551 *feed)
{
    int rc;
    T64VBoardStartTailM480 tail = {.event_filter = next->worker.event_history};
    t64v_original_dispatch_event_gate(&next->setup, &tail);
    result->filtered_event = tail.event_after;
    next->entry.source_stop_pc = tail.stop_pc;
    memcpy(next->entry.parent.source_scene_be64, next->setup.scene, 64);
    T64VBoardStartEventsM481 events;
    rc = t64v_rom_board_start_events_m481(rom, &next->setup, &next->entry, &tail,
        &next->audio, &events);
    if (rc) return rc;
    if (events.stop_pc == 0x800203CCU) {
        /* On the first return, -1 -> 13 calls 258D0. Disabled audio takes
         * its immediate return. Enabled audio can wait on a queue or DMA. */
        if (!next->audio.disabled || events.old_mapping != -1 || events.new_mapping != 13) {
            rc = T64V_ROM_ERR_BOUND;
            return rc;
        }
        next->entry.source_stop_pc = events.stop_pc = 0x800203D4U;
    }
    T64VBoardStartProducerM482 producer;
    rc = t64v_original_board_start_producer_m482(&next->setup, &next->entry, &next->slot,
        &events, &next->graph, &producer);
    if (rc) return rc;
    rc=t64v_pad_suffix_m611(feed,next->setup.scene,&next->finish.global_seed,&next->finish.global_800dd554);
    if(rc)return rc;
    rc=t64v_pad_feed_m551(next->setup.input,pads,feed);if(rc)return rc;
    rc = t64v_rom_board_next_worker_m485(rom, &next->setup, &next->entry, &next->slot,
        &producer, &next->graph, &next->worker);
    if(!rc)result->next_pc=next->worker.stop_pc;
    return rc;
}

static int frame_step(T64VRom *rom, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VOuterSetupM513 *report, int stage_one, int joining,T64VPadFeedM551 *feed)
{
    if (!rom || !next_pads || !frame || !report) return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer buffers[] = {
        {rom, sizeof(*rom)}, {rom->cache, rom->cache_size}, {next_pads, 64},
        {frame, sizeof(*frame)}, {report, sizeof(*report)}
    };
    if (!t64v_board_buffers_disjoint(buffers, sizeof(buffers)/sizeof(buffers[0])))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified) return T64V_ROM_ERR_REVISION;

    if (frame->entry.source_handler_caller_ra != 0x80020570U ||
        !t64v_board_outer_history(frame->setup.scene,frame->entry.parent.source_selected_pc) ||
        frame->worker.stop_pc != 0x8001FD18U || frame->entry.source_stop_pc != frame->worker.stop_pc ||
        frame->worker.dispatch_token || memcmp(frame->setup.scene, frame->entry.parent.source_scene_be64, 64))
        return T64V_ROM_ERR_PARAM;

    T64VMultiFrameM505 *next = malloc(sizeof(*next));
    if (!next) return T64V_ROM_ERR_MEMORY;
    *next = *frame;
    T64VOuterSetupM513 result;
    int rc = body(rom, &next->setup, next->worker.flags_or,
        next->worker.counters_sum, &result, stage_one, joining?&next->slot:NULL,0,joining==2);
    if (rc) goto done;
    if (result.action == T64V_OUTER_SETUP_JOIN_ENTRY) {rc = T64V_ROM_ERR_BOUND;goto done;}
    if(result.action==T64V_OUTER_SETUP_JOIN_START || result.action==T64V_OUTER_SETUP_SINGLE_START){
        next->entry.source_stop_pc=result.next_pc=0x800202D8U;
        memcpy(next->entry.parent.source_scene_be64,next->setup.scene,64);
        *frame=*next;*report=result;goto done;
    }
    rc=outer_tail_m564(rom,next_pads,next,&result,feed);
    if(!rc){*frame=*next;*report=result;}
done:
    free(next);
    return rc;
}

int t64v_rom_outer_setup_body_m513(T64VRom *rom, T64VOriginalSetupStateM468 *setup,
    uint32_t flags, uint32_t connected, T64VOuterSetupM513 *report)
{
    return body(rom,setup,flags,connected,report,0,NULL,0,0);
}
int t64v_rom_outer_gametype_body_m514(T64VRom *rom, T64VOriginalSetupStateM468 *setup,
    uint32_t flags, uint32_t connected, T64VOuterSetupM513 *report)
{
    return body(rom,setup,flags,connected,report,1,NULL,0,0);
}
int t64v_rom_cold_setup_body_m603(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    uint32_t flags,uint32_t connected,T64VOuterSetupM513 *report)
{
    if(!rom||!setup||!report)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{report,sizeof(*report)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    int stage=t64v_read_be16(setup->scene+44);
    if(stage<0||stage>3)return -1;
    T64VOriginalSetupStateM468 n=*setup;T64VOuterSetupM513 result;
    int rc=body(rom,&n,flags,connected,&result,stage,NULL,1,0);
    if(rc)return rc;
    if(result.action==T64V_OUTER_SETUP_JOIN_ENTRY)return T64V_ROM_ERR_BOUND;
    *setup=n;*report=result;return 0;
}
int t64v_rom_cold_join_body_m727(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    uint32_t flags,uint32_t connected,T64VBoardCreateSlotM472 *slot,T64VOuterSetupM513 *report)
{
    if(!rom||!setup||!slot||!report)return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{slot,sizeof(*slot)},{report,sizeof(*report)}};
    if(!t64v_board_buffers_disjoint(r,5))return T64V_ROM_ERR_PARAM;
    T64VBoardCreateSlotM472 *next=malloc(sizeof(*next));
    if(!next)return T64V_ROM_ERR_MEMORY;
    *next=*slot;
    T64VOriginalSetupStateM468 staged=*setup;
    T64VOuterSetupM513 result;
    int rc=body(rom,&staged,flags,connected,&result,1,next,1,0);
    if(!rc){*setup=staged;*slot=*next;*report=result;}
    free(next);return rc;
}
int t64v_rom_outer_setup_m513(T64VRom *rom, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VOuterSetupM513 *report)
{
    return frame_step(rom,next_pads,frame,report,0,0,NULL);
}
int t64v_rom_outer_gametype_m514(T64VRom *rom, const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame, T64VOuterSetupM513 *report)
{
    return frame_step(rom,next_pads,frame,report,1,0,NULL);
}

int t64v_rom_outer_join_m515(T64VRom *rom,const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report)
{
    return frame_step(rom,next_pads,frame,report,1,1,NULL);
}

int t64v_rom_outer_join_feed_m738(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report,T64VPadFeedM551 *feed)
{
    return frame_step(rom,pads,frame,report,1,1,feed);
}

/* Opt-in retained single-player owner uses the same cartridge join body.
 * The old standalone M515/M738 adapter continues to reject count one. */
int t64v_rom_outer_join_switch_feed_m758(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report,T64VPadFeedM551 *feed)
{
    if(!frame||t64v_read_be16(frame->setup.scene+4)!=1)return -1;
    return frame_step(rom,pads,frame,report,1,2,feed);
}

int t64v_rom_outer_settings_m518(T64VRom *rom,const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report)
{
    return frame_step(rom,next_pads,frame,report,2,0,NULL);
}
int t64v_rom_outer_ready_m518(T64VRom *rom,const uint8_t next_pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *report)
{
    return frame_step(rom,next_pads,frame,report,3,0,NULL);
}

int t64v_rom_outer_frame_feed_m551(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,T64VOuterSetupM513 *out,int stage,T64VPadFeedM551 *feed)
{
    if(stage<0 || stage>3)return -1;
    return frame_step(rom,pads,frame,out,stage,0,feed);
}

/* M562: source phase4 body from 1FA70 to 202D8. The owner of the
 * original resource-readiness globals supplies their live values.
 * Category0..2 confirmation, cursor navigation (including OPTION),
 * and pending/busy readiness are supported. Title/option transitions
 * and negative-wait side effects are deliberately external boundaries. */
static int main_mode_body(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    uint32_t pending,uint32_t busy,uint32_t mode,T64VOuterSetupM513 *out,uint32_t *resource)
{
    if(!rom||!setup||!out)return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {setup,sizeof(*setup)},{out,sizeof(*out)},{resource,resource?sizeof(*resource):0}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    if(!rom->file||!rom->fully_verified)return T64V_ROM_ERR_REVISION;
    uint32_t next_resource=resource?*resource:0;
    T64VOriginalSetupStateM468 n=*setup;
    uint8_t *s=n.scene;
    if(t64v_read_be16(s+20)!=4||t64v_read_be16(s+22)!=4||t64v_read_be16(s+24)!=4)
        return T64V_ROM_ERR_PARAM;
    T64VOriginalSceneInputAggregate a;
    if(t64v_original_scene_input_aggregate(n.input,&a))return T64V_ROM_ERR_PARAM;
    T64VOuterSetupM513 r={.action=T64V_OUTER_SETUP_SELECT,.next_pc=0x800202D8U};
    t64v_write_be16(s+58,-1);
    if(pending){
        t64v_write_be16(s+60,0);
    }else{
        if(t64v_original_scene_prepare_pattern(n.prepare_control,n.prepare_masks,n.prepare_output))
            return T64V_ROM_ERR_PARAM;
        if(busy){
            /* Original SH stores only low16, no signed overflow. */
            unsigned bits=(mode*4U+1U)&0xffffU;
            t64v_write_be16(s+60,(int16_t)(bits<32768U?(int32_t)bits:(int32_t)bits-65536));
        }else{
            t64v_write_be16(s+60,255);
            unsigned flags=a.flags_or;
            int selected=t64v_read_be16(s+40),old=selected;
            if(selected<0||selected>3)return T64V_ROM_ERR_BOUND;
            if(flags)t64v_write_be16(s+8,1800);
            if(flags&0x4000U){
                if(!resource||*resource)return T64V_ROM_ERR_BOUND;
                uint8_t b[4];
                int rc=t64v_rom_read(rom,0x80041d48U-0x7ffff400U,b,4);
                if(rc)return rc;
                next_resource=t64v_read_be32(b);
                t64v_write_be16(s+8,1800);
                t64v_write_be16(s+24,3);
                t64v_write_be16(s+12,0);
                t64v_write_be16(s+14,45);
                select_controller(&n,0x4000U);
                n.event|=0x40U;r.action=T64V_OUTER_SETUP_CANCEL;
            }else if(flags&0x9000U){
                if(selected==3)return T64V_ROM_ERR_BOUND;
                t64v_write_be16(s+8,1800);
                t64v_write_be16(s+24,6+2*selected);
                select_controller(&n,0x9000U);
                t64v_write_be16(s+42,0);t64v_write_be16(s+44,0);
                n.event|=0x800U;r.action=T64V_OUTER_SETUP_CONFIRM;
            }else{
                if(flags&0x800U)--selected;
                if(selected<0)selected=3;
                if(flags&0x400U)++selected;
                if(selected>3)selected=0;
                if(flags&0xc00U)select_controller(&n,0xc00U);
                t64v_write_be16(s+40,selected);
                if(old!=selected)n.event|=0x400U;
            }
            T64VOriginalResourceNonemptyTail m;
            T64VScene4CommonTail g={0};
            int rc=t64v_menu_record_metrics(rom,0x80046B98U,5U,(unsigned)selected+1U,&m);
            if(rc)return rc;
            rc=t64v_original_scene4_common_tail_postlookup(&g,m.word1,m.word0,
                (uint32_t)(int32_t)t64v_read_be16(s+62));
            if(rc)return rc;
            uint8_t *p=s+72;
            t64v_write_be16(p,g.f0);t64v_write_be16(p+2,g.f2);
            t64v_write_be16(p+4,g.f4);t64v_write_be16(p+6,g.f6);
            t64v_write_be16(p+8,g.f8);t64v_write_be16(p+10,g.f10);
            t64v_write_be16(p+12,g.f12);p[22]=g.f22;p[23]=g.f23;p[24]=g.f24;
            if(t64v_read_be16(s+24)==4&&t64v_read_be16(s+8)<0){
                if(!resource)return T64V_ROM_ERR_BOUND;
                rc=t64v_rom_request_attract_m714(rom,s,&next_resource);
                if(rc)return rc;
            }
            int desired=t64v_read_be16(s+24);
            if(desired!=4){
                t64v_write_be16(s+26,4);t64v_write_be16(s+22,desired);
                if(t64v_original_four_slot_input_clear(n.input,15))return T64V_ROM_ERR_PARAM;
                r.input_clears=1;
            }
        }
    }
    if(resource)*resource=next_resource;
    *setup=n;*out=r;return 0;
}

int t64v_rom_main_mode_body_m562(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    uint32_t pending,uint32_t busy,uint32_t mode,T64VOuterSetupM513 *out)
{
    return main_mode_body(rom,setup,pending,busy,mode,out,NULL);
}

int t64v_rom_cold_main_mode_m693(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    uint32_t pending,uint32_t busy,uint32_t mode,T64VOuterSetupM513 *out,uint32_t *resource)
{
    if(!resource)return T64V_ROM_ERR_PARAM;
    return main_mode_body(rom,setup,pending,busy,mode,out,resource);
}

/* M564: actual phase4 worker, explicit resource readiness gates.
 * The previously recovered outer tail performs event/audio/encoding,
 * fresh pad copy and original next dispatch. */
int t64v_rom_main_mode_feed_m565(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,uint32_t pending,uint32_t busy,uint32_t mode,
    T64VOuterSetupM513 *out,T64VPadFeedM551 *feed)
{
    if(!rom||!pads||!frame||!out)return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pads,64},{frame,sizeof(*frame)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    if(!rom->file||!rom->fully_verified)return T64V_ROM_ERR_REVISION;
    if(frame->entry.source_handler_caller_ra!=0x80020570U ||
       !t64v_board_outer_history(frame->setup.scene,frame->entry.parent.source_selected_pc) ||
       !t64v_board_main_mode_scene_m564(frame->setup.scene) ||
       frame->worker.stop_pc!=0x8001FA70U || frame->entry.source_stop_pc!=frame->worker.stop_pc ||
       frame->worker.dispatch_token || memcmp(frame->setup.scene,frame->entry.parent.source_scene_be64,64))
        return T64V_ROM_ERR_PARAM;
    T64VOriginalSceneInputAggregate aggregate;
    if(t64v_original_scene_input_aggregate(frame->setup.input,&aggregate)||
       aggregate.flags_or!=frame->worker.flags_or||aggregate.counters_sum!=frame->worker.counters_sum)
        return T64V_ROM_ERR_PARAM;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    *n=*frame;
    T64VOuterSetupM513 r;
    int rc=t64v_rom_main_mode_body_m562(rom,&n->setup,pending,busy,mode,&r);
    if(!rc)rc=outer_tail_m564(rom,pads,n,&r,feed);
    if(!rc){*frame=*n;*out=r;}
    free(n);return rc;
}

int t64v_rom_main_mode_frame_m564(T64VRom *rom,const uint8_t pads[64],
    T64VMultiFrameM505 *frame,uint32_t pending,uint32_t busy,uint32_t mode,
    T64VOuterSetupM513 *out)
{
    return t64v_rom_main_mode_feed_m565(rom,pads,frame,pending,busy,mode,out,NULL);
}
