#ifndef T64V_BOARD_ACTIVE_NORMAL_INTERNAL_H
#define T64V_BOARD_ACTIVE_NORMAL_INTERNAL_H
#include "t64v_join_setup_internal.h"

/* UPDATE selector 3 can return to ordinary play with one single-player
 * board, or with at least two surviving multiplayer participants. */
static inline int t64v_board_normal_survivors(const uint8_t *scene)
{
    int players = t64v_read_be16(scene + 4);
    unsigned participants = (uint16_t)t64v_read_be16(scene + 64);
    unsigned eliminated = (uint16_t)t64v_read_be16(scene + 66);
    if (players == 1)
        return eliminated == 0;
    if (players < 2 || players > 4 || participants > 15U || (eliminated & ~participants))
        return 0;
    unsigned count = 0;
    for (unsigned bits = participants; bits; bits &= bits - 1U)
        ++count;
    unsigned remaining = participants ^ eliminated;
    return count == (unsigned)players && (remaining & (remaining - 1U)) != 0U;
}
/* Single-player pause retains ordinary selector3 and owner mask. */
static inline int t64v_board_pause_scene(const uint8_t *s)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64);
    int owner=t64v_read_be16(s+70),phase=t64v_read_be16(s+20);
    return t64v_read_be16(s+4)==1 && mask && mask<=8U && !(mask&(mask-1U)) &&
        !t64v_read_be16(s+66) && (phase==5 || phase==7 || phase==9) &&
        t64v_read_be16(s+24)==phase && t64v_read_be16(s+28)==3 &&
        t64v_read_be16(s+30)==3 && owner>=0 && owner<=4 &&
        (!owner || (mask==(1U<<(owner-1)) && s[0x149]<=1));
}
/* Original pause scans board+314, not the elimination flag. An
 * eliminated participant can own pause while two survivors remain. */
static inline int t64v_board_multi_pause_scene(const uint8_t *s)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64);
    int owner=t64v_read_be16(s+70),phase=t64v_read_be16(s+20);
    return t64v_read_be16(s+4)>=2 && t64v_board_normal_survivors(s) &&
        (phase==5 || phase==7 || phase==9) && t64v_read_be16(s+24)==phase &&
        t64v_read_be16(s+28)==3 && t64v_read_be16(s+30)==3 &&
        owner>=0 && owner<=4 &&
        (!owner || ((mask&(1U<<(owner-1))) && s[0x149]<=1));
}
/* Confirmed single-player pause quit, before/after the common tail. */
static inline int t64v_board_pause_quit_tail(const uint8_t *s,int after)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64);
    int owner=t64v_read_be16(s+62),phase=t64v_read_be16(s+20);
    return t64v_read_be16(s+4)==1 && owner>=0 && owner<4 && mask==(1U<<owner) &&
        !t64v_read_be16(s+66) && (phase==5 || phase==7 || phase==9) &&
        t64v_read_be16(s+24)==phase+1 && t64v_read_be16(s+28)==3 &&
        t64v_read_be16(s+30)==3 && !t64v_read_be16(s+70) && s[0x149]==1 &&
        t64v_read_be16(s+44)==1 && t64v_read_be16(s+8)==1800-after &&
        (!after || (t64v_read_be16(s+22)==phase+1 && t64v_read_be16(s+26)==phase));
}
/* Multiplayer 1555C clears owner and participant mask after quit,
 * but leaves the previous elimination mask for the next creation. */
static inline int t64v_board_multi_pause_quit_tail(const uint8_t *s,int after)
{
    int count=t64v_read_be16(s+4),phase=t64v_read_be16(s+20);
    unsigned dead=(uint16_t)t64v_read_be16(s+66),n=0;
    for(unsigned bits=dead;bits;bits&=bits-1U)n++;
    return count>=2 && count<=4 && dead<=15U && n<=(unsigned)(count-2) &&
        !t64v_read_be16(s+64) && !t64v_read_be16(s+62) &&
        (phase==5 || phase==7 || phase==9) && t64v_read_be16(s+24)==phase+1 &&
        t64v_read_be16(s+28)==3 && t64v_read_be16(s+30)==3 &&
        !t64v_read_be16(s+70) && s[0x149]==1 && t64v_read_be16(s+44)==1 &&
        t64v_read_be16(s+8)==1800-after &&
        (!after || (t64v_read_be16(s+22)==phase+1 && t64v_read_be16(s+26)==phase));
}
/* Pending selector4 after real last-player-standing transition.
 * Timer is 240 before handler tail, 239 after the decrement. */
static inline int t64v_board_winner_pending(const uint8_t *scene,int timer)
{
    unsigned players=(uint16_t)t64v_read_be16(scene+4);
    unsigned mask=(uint16_t)t64v_read_be16(scene+64);
    unsigned dead=(uint16_t)t64v_read_be16(scene+66);
    unsigned n=0,remain=mask^dead;
    for(unsigned x=mask;x;x&=x-1U)++n;
    return players>=2 && players<=4 && mask<=15U && !(dead&~mask) &&
           n==players && !(remain&(remain-1U)) &&
           t64v_read_be16(scene+28)==3 && t64v_read_be16(scene+30)==4 &&
           t64v_read_be16(scene+32)==7 && t64v_read_be16(scene+70)==0 &&
           t64v_read_be16(scene+8)==timer &&
           t64v_read_be16(scene+20)==t64v_read_be16(scene+24);
}
/* Original single-player end: top-out requests9/10 at timer120;
 * mode2 objective requests5 at timer1. Distinct from round wins. */
static inline int t64v_board_single_end_pending(const uint8_t *s,int after)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64),dead=(uint16_t)t64v_read_be16(s+66);
    int saved=t64v_read_be16(s+32),timer=t64v_read_be16(s+8);
    return t64v_read_be16(s+4)==1 && mask && mask<=8U && !(mask&(mask-1U)) &&
        t64v_read_be16(s+28)==3 && t64v_read_be16(s+30)==4 &&
        t64v_read_be16(s+70)==0 && t64v_read_be16(s+20)==t64v_read_be16(s+24) &&
        ((dead==mask && (saved==9 || saved==10) && timer==120-after) ||
         (!dead && saved==5 && t64v_read_be16(s+6)==2 && timer==1-after));
}
/* Selector4's countdown is the same original board sweep but without
 * copying 32A to 32B or checking Start. It may queue saved selector7. */
static inline int t64v_board_result_shape(const uint8_t *s)
{
    unsigned players=(uint16_t)t64v_read_be16(s+4);
    unsigned mask=(uint16_t)t64v_read_be16(s+64);
    unsigned dead=(uint16_t)t64v_read_be16(s+66);
    unsigned n=0,remain=mask^dead;
    for(unsigned x=mask;x;x&=x-1U)++n;
    return players>=2 && players<=4 && mask<=15U && !(dead&~mask) &&
        n==players && !(remain&(remain-1U)) &&
        t64v_read_be16(s+32)==7 &&
        t64v_read_be16(s+70)==0 && t64v_read_be16(s+20)==t64v_read_be16(s+24);
}
static inline int t64v_board_result_scene(const uint8_t *s)
{
    return t64v_board_result_shape(s) && t64v_read_be16(s+28)==4;
}
static inline int t64v_board_result_sweep_scene(const uint8_t *s)
{
    int timer=t64v_read_be16(s+8);
    return t64v_board_result_scene(s) && t64v_read_be16(s+30)==4 && timer>=0 && timer<=239;
}
static inline int t64v_board_result_tail_scene(const uint8_t *s,int after)
{
    int timer=t64v_read_be16(s+8),sel=t64v_read_be16(s+30);
    return t64v_board_result_scene(s) &&
        ((sel==4 && timer>=(!after) && timer<=239-after) ||
         (sel==7 && timer==240-after));
}
/* Single-player selector4 uses the same original sweep/clear but
 * the saved selector and initial timer differ from multiplayer. */
static inline int t64v_board_single_result_shape(const uint8_t *s)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64),dead=(uint16_t)t64v_read_be16(s+66);
    int saved=t64v_read_be16(s+32);
    return t64v_read_be16(s+4)==1 && mask && mask<=8U && !(mask&(mask-1U)) &&
        t64v_read_be16(s+28)==4 && t64v_read_be16(s+70)==0 &&
        t64v_read_be16(s+20)==t64v_read_be16(s+24) &&
        ((dead==mask && (saved==9 || saved==10)) ||
         (!dead && saved==5 && t64v_read_be16(s+6)==2));
}
static inline int t64v_board_single_countdown_scene(const uint8_t *s)
{
    int timer=t64v_read_be16(s+8);
    return t64v_board_single_result_shape(s) && t64v_read_be16(s+30)==4 &&
        timer>=0 && timer<=(t64v_read_be16(s+32)==5?0:119);
}
static inline int t64v_board_single_countdown_tail(const uint8_t *s,int after)
{
    int timer=t64v_read_be16(s+8),sel=t64v_read_be16(s+30),saved=t64v_read_be16(s+32);
    return t64v_board_single_result_shape(s) &&
        ((sel==4 && saved!=5 && timer>=1-after && timer<=119-after) ||
         (sel==saved && timer==240-after && !s[0x149]));
}
/* Single-player top-out high-score name editor, before encoded-save
 * insertion. Timer may be negative while the user is choosing letters. */
static inline int t64v_board_highscore_scene(const uint8_t *s)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64);
    return t64v_read_be16(s+4)==1 && mask && mask<=8U && !(mask&(mask-1U)) &&
        t64v_read_be16(s+66)==(int)mask && t64v_read_be16(s+32)==9 &&
        t64v_read_be16(s+28)==9 && t64v_read_be16(s+30)==9 &&
        t64v_read_be16(s+70)==0 && t64v_read_be16(s+20)==t64v_read_be16(s+24) &&
        s[0x149]<=1;
}
/* Selector9 completion queues10 only when the completed-name wait
 * expires, leaving the original timer at zero before the common tail. */
static inline int t64v_board_highscore_tail(const uint8_t *s,int after)
{
    if(t64v_board_highscore_scene(s))return 1;
    if(t64v_read_be16(s+30)!=10 || s[0x149] ||
       t64v_read_be16(s+8)!=-after)return 0;
    uint8_t copy[360];
    for(unsigned i=0;i<360;i++)copy[i]=s[i];
    t64v_write_be16(copy+30,9);
    return t64v_board_highscore_scene(copy);
}
/* Ordinary single-player B-Type objective, from the completed selector4
 * countdown through selector5 and the following selector1 board reset. */
static inline int t64v_board_objective_match(const uint8_t *s)
{
    unsigned mask = (uint16_t)t64v_read_be16(s + 64);
    return t64v_read_be16(s + 4) == 1 && t64v_read_be16(s + 6) == 2 &&
        t64v_read_be16(s + 20) == 5 && t64v_read_be16(s + 22) == 5 &&
        t64v_read_be16(s + 24) == 5 && t64v_read_be16(s + 32) == 5 &&
        mask && mask <= 8U && !(mask & (mask - 1U)) &&
        t64v_read_be16(s + 66) == 0 && !s[0x149];
}
static inline int t64v_board_objective_scene(const uint8_t *s, int after)
{
    int timer = t64v_read_be16(s + 8), next = t64v_read_be16(s + 30);
    if (!t64v_board_objective_match(s) || t64v_read_be16(s + 28) != 5 ||
        t64v_read_be16(s + 70) != 0)
        return 0;
    if (after < 0)
        return next == 5 && timer >= 0 && timer <= 239;
    return (next == 5 && timer >= 1 - after && timer <= 239 - after) ||
        (next == 1 && timer == -after);
}
static inline int t64v_board_objective_restart_scene(const uint8_t *s, int after)
{
    return t64v_board_objective_match(s) && t64v_read_be16(s + 28) == 1 &&
        t64v_read_be16(s + 30) == (after < 0 ? 1 : 2) &&
        t64v_read_be16(s + 70) == (after < 0 ? 0 : 1) &&
        t64v_read_be16(s + 8) == (after > 0 ? -2 : -1);
}

/* Original selector7 selects restart1 or match-result8, then
 * selector8 requests10. No change to the saved winner mask. */
static inline int t64v_board_round_scene(const uint8_t *s,uint32_t selected,int after)
{
    int latched=t64v_read_be16(s+28),next=t64v_read_be16(s+30);
    int timer=t64v_read_be16(s+8);
    if(!t64v_board_result_shape(s))return 0;
    if(selected==0x800154A4U)
        return latched==7 && (after<0?next==7:next==1 || next==8) && timer==239-(after>0);
    if(selected==0x800154D4U)
        return latched==8 && next==(after<0?8:10) && timer==238-(after>0);
    return 0;
}
static inline int t64v_board_restart_scene(const uint8_t *s,int after)
{
    unsigned players=(uint16_t)t64v_read_be16(s+4),mask=(uint16_t)t64v_read_be16(s+64),n=0;
    for(unsigned x=mask;x;x&=x-1U)n++;
    return players>=2 && players<=4 && mask<=15U && n==players &&
        t64v_read_be16(s+28)==1 && t64v_read_be16(s+30)==(after<0?1:2) &&
        t64v_read_be16(s+70)==(after<0?0:1) &&
        (after<0 || t64v_read_be16(s+66)==0) &&
        t64v_read_be16(s+20)==t64v_read_be16(s+24);
}
static inline int t64v_board_final_menu_scene(const uint8_t *s)
{
    return t64v_board_result_shape(s) && t64v_read_be16(s+28)==10 &&
        t64v_read_be16(s+30)==10 && s[0x149]<=1;
}
/* Single-player replay screen carries the eliminated owner and
 * saved9 (record) or10 (nonrecord) through the YES/NO selection. */
static inline int t64v_board_single_retry_shape(const uint8_t *s)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64);
    int saved=t64v_read_be16(s+32);
    return t64v_read_be16(s+4)==1 && mask && mask<=8U && !(mask&(mask-1U)) &&
        t64v_read_be16(s+66)==(int)mask && (saved==9 || saved==10) &&
        t64v_read_be16(s+70)==0 && t64v_read_be16(s+20)==t64v_read_be16(s+24) &&
        s[0x149]<=1;
}
static inline int t64v_board_single_retry_scene(const uint8_t *s)
{
    return t64v_board_single_retry_shape(s) && t64v_read_be16(s+28)==10 &&
        t64v_read_be16(s+30)==10;
}
static inline int t64v_board_single_retry_tail(const uint8_t *s,int after)
{
    if(!t64v_board_single_retry_shape(s) || t64v_read_be16(s+28)!=10)return 0;
    int next=t64v_read_be16(s+30);
    return next==10 || (next==0 && !s[0x149]) ||
        (next==11 && s[0x149]==1 && t64v_read_be16(s+8)==1800-after);
}
static inline int t64v_board_single_replay_scene(const uint8_t *s)
{
    return t64v_board_single_retry_shape(s) && t64v_read_be16(s+28)==0 &&
        t64v_read_be16(s+30)==0 && !s[0x149];
}
static inline int t64v_board_single_exit_scene(const uint8_t *s)
{
    return t64v_board_single_retry_shape(s) && t64v_read_be16(s+28)==11 &&
        t64v_read_be16(s+30)==11 && s[0x149]==1 &&
        t64v_read_be16(s+8)>=-1 && t64v_read_be16(s+8)<=1799;
}
static inline int t64v_board_single_exit_tail(const uint8_t *s,int after)
{
    if(t64v_board_single_exit_scene(s))return 1;
    int phase=t64v_read_be16(s+20);
    if((phase!=5 && phase!=7 && phase!=9) || t64v_read_be16(s+24)!=phase+1 ||
       t64v_read_be16(s+44)!=0 || t64v_read_be16(s+8)!=1800-after ||
       (after && (t64v_read_be16(s+22)!=phase+1 || t64v_read_be16(s+26)!=phase)))return 0;
    uint8_t copy[360];for(unsigned i=0;i<360;i++)copy[i]=s[i];
    t64v_write_be16(copy+24,phase);
    t64v_write_be16(copy+8,1799);
    return t64v_board_single_exit_scene(copy);
}
/* Post-confirmation boundaries only; phase change clears participants
 * but not the physical board status records until the next scene. */
static inline int t64v_board_final_confirm_scene(const uint8_t *s,int after)
{
    int phase=t64v_read_be16(s+20),next=t64v_read_be16(s+30);
    int count=t64v_read_be16(s+4);
    if((phase!=5 && phase!=7 && phase!=9) || count<2 || count>4 ||
       t64v_read_be16(s+28)!=10 || t64v_read_be16(s+70)!=0 ||
       t64v_read_be16(s+32)!=7)return 0;
    if(!s[0x149] && next==0)
        return t64v_board_result_shape(s);
    return s[0x149]==1 && next==10 && t64v_read_be16(s+24)==phase+1 &&
        t64v_read_be16(s+62)==0 && t64v_read_be16(s+64)==0 &&
        t64v_read_be16(s+44)==0 && t64v_read_be16(s+8)==1800-after &&
        (!after || (t64v_read_be16(s+22)==phase+1 && t64v_read_be16(s+26)==phase));
}
/* Retained gameplay history shared by post-match setup and mode menu.
 * These are not cold-boot scene fixtures. */
static inline int t64v_board_retained_outer_result(const uint8_t *s)
{
    int players=t64v_read_be16(s+4);
    return
        ((players >= 2 && players <= 4 && t64v_read_be16(s + 28) == 10 &&
          t64v_read_be16(s + 30) == 10 && t64v_read_be16(s + 32) == 7) ||
         (players == 1 && t64v_read_be16(s + 28) == 11 &&
          t64v_read_be16(s + 30) == 11 &&
          (t64v_read_be16(s + 32) == 9 || t64v_read_be16(s + 32) == 10)) ||
         (players == 1 && t64v_read_be16(s+28)==3 && t64v_read_be16(s+30)==3 &&
          !t64v_read_be16(s+66)) ||
         (players>=2 && players<=4 && t64v_read_be16(s+28)==3 &&
          t64v_read_be16(s+30)==3 && (uint16_t)t64v_read_be16(s+66)<=15U)) &&
        s[0x149] == 1 && t64v_read_be16(s + 70) == 0;
}

/* Decoded or ready-to-encode setup stage zero after a match, or after
 * returning through the actual phase4 main mode selector. */
static inline int t64v_board_postmatch_setup_scene(const uint8_t *s)
{
    int phase=t64v_read_be16(s+20),next=t64v_read_be16(s+22);
    int previous=t64v_read_be16(s+18),stage=t64v_read_be16(s+44);
    int cat=t64v_read_be16(s+40);
    return (phase==6||phase==8||phase==10) &&
        (previous==phase-1||previous==phase||
         (previous==4&&stage==0&&cat==(phase-6)/2)) &&
        (stage==0||((stage>=1&&stage<=3)&&next==phase)) &&
        (next==phase||next==4) && t64v_read_be16(s+24)==next &&
        t64v_board_retained_outer_result(s);
}

static inline int t64v_board_main_mode_scene_m564(const uint8_t *s)
{
    int previous=t64v_read_be16(s+18),next=t64v_read_be16(s+22);
    int cat=t64v_read_be16(s+40);
    return t64v_read_be16(s+20)==4 &&
        (previous==4||previous==6||previous==8||previous==10) &&
        cat>=0&&cat<=3 && !t64v_read_be16(s+44) &&
        (next==4||(cat<3&&next==6+2*cat)) &&
        t64v_read_be16(s+24)==next && t64v_board_retained_outer_result(s);
}

/* The outer worker has no UPDATE frame of its own. Keep the historical
 * selector tied to the retained count and actual preceding result. */
static inline int t64v_board_outer_history(const uint8_t *s,uint32_t selected)
{
    if(selected==0x800151B0U)
        return ((t64v_read_be16(s+4)==1 && !t64v_read_be16(s+66)) ||
                (t64v_read_be16(s+4)>=2 && t64v_read_be16(s+4)<=4 &&
                 (uint16_t)t64v_read_be16(s+66)<=15U)) &&
            (t64v_read_be16(s+28)==3 || (t64v_read_be16(s+28)==0 &&
                ((t64v_read_be16(s+42)==3 && t64v_read_be16(s+44)==3) ||
                 (t64v_read_be16(s+42)==1 &&
                  t64v_read_be16(s+44)==1 && t64v_join_choice_selected(s)))));
    return selected==(t64v_read_be16(s+4)==1?0x80015528U:0x80015510U);
}

/* M515 all-ready request, before/after the outer dispatch. The count
 * still describes the old match until the case-zero M471 recount. */
static inline int t64v_board_join_start_scene(const uint8_t *s,int decoded)
{
    unsigned mask=(uint16_t)t64v_read_be16(s+64),count=0;
    if(mask>15U)return 0;
    for(unsigned i=0;i<4;i++)if(mask&(1U<<i)){
        if((s[135+64*i]&7U)!=7U)return 0;
        ++count;
    }
    /* The retained game may have been single-player. Selector zero
     * recounts the newly joined mask, not this old count. */
    const int setup_phase=t64v_join_setup_phase(s),play_phase=setup_phase-1;
    return t64v_join_choice_selected(s) && count>=2 && (play_phase!=9 || count==2) &&
        t64v_read_be16(s+4)>=1 && t64v_read_be16(s+4)<=4 &&
        t64v_read_be16(s+18)==setup_phase && t64v_read_be16(s+20)==(decoded?play_phase:setup_phase) &&
        t64v_read_be16(s+22)==play_phase && t64v_read_be16(s+24)==play_phase &&
        t64v_read_be16(s+26)==setup_phase && t64v_read_be16(s+28)==0 &&
        t64v_read_be16(s+30)==0 && t64v_read_be16(s+6)==1 &&
        t64v_read_be16(s+42)==1 && t64v_read_be16(s+44)==1 &&
        t64v_read_be16(s+70)==0;
}

/* M518 single-player ready confirmation: the old multiplayer count
 * survives until original selector0 recounts the one-bit mask. */
static inline int t64v_board_single_start_scene(const uint8_t *s,int decoded)
{
    int owner=t64v_read_be16(s+62),mode=t64v_read_be16(s+6),layout=t64v_read_be16(s+38);
    int category=t64v_read_be16(s+40);
    int phase=6+2*category;
    return category>=0 && category<=2 && owner>=0 && owner<4 && mode>=1 && mode<=3 && layout>=0 && layout<=5 &&
        t64v_read_be16(s+64)==(int)(1U<<owner) &&
        t64v_read_be16(s+4)>=1 && t64v_read_be16(s+4)<=4 &&
        t64v_read_be16(s+18)==phase && t64v_read_be16(s+20)==(decoded?phase-1:phase) &&
        t64v_read_be16(s+22)==phase-1 && t64v_read_be16(s+24)==phase-1 &&
        t64v_read_be16(s+26)==phase && t64v_read_be16(s+28)==0 &&
        t64v_read_be16(s+30)==0 &&
        t64v_read_be16(s+42)==3 && t64v_read_be16(s+44)==3 &&
        t64v_read_be16(s+46+2*category)==0 && t64v_read_be16(s+70)==0;
}
static inline uint32_t t64v_board_sweep_return(uint32_t selected)
{
    return selected==0x800151B0U?0x800151F8U:selected+8U;
}
static inline int t64v_board_sweep_scene(const uint8_t *s,uint32_t selected,uint32_t flags)
{
    if(selected==0x80015428U)return t64v_board_objective_scene(s,-1);
    if(selected==0x800154ECU)return t64v_board_highscore_scene(s);
    if(selected==0x80015510U)return t64v_board_final_menu_scene(s) || t64v_board_single_retry_scene(s);
    if(selected==0x800153F4U)return t64v_board_result_sweep_scene(s) || t64v_board_single_countdown_scene(s);
    if(selected==0x800154A4U || selected==0x800154D4U)return t64v_board_round_scene(s,selected,-1);
    return selected==0x800151B0U && !(flags&0x1000U) &&
        t64v_read_be16(s+28)==3 && t64v_read_be16(s+30)==3 && t64v_read_be16(s+70)==0;
}
#endif
