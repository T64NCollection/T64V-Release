#include "t64v_session_save_m550.h"
#include "../recovered/score_eeprom_repair_m416.h"
#include "../recovered/score_eeprom_validate_m415.h"
#include "../recovered/scene_data_word_encode.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

enum { IMAGE_BYTES=404, PATH_BYTES=512 };
typedef struct {
    uint8_t image[IMAGE_BYTES],decoded[388];
    uint32_t sequence;
    int status; /* 0 absent, 1 valid, 2 corrupt, -1 I/O error */
} Slot;

static uint32_t get32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static void put32(uint8_t *p,uint32_t n)
{
    p[0]=(uint8_t)(n>>24);p[1]=(uint8_t)(n>>16);p[2]=(uint8_t)(n>>8);p[3]=(uint8_t)n;
}
static uint32_t crc(const uint8_t *p,size_t n)
{
    uint32_t c=UINT32_MAX;
    for(size_t i=0;i<n;i++){
        c^=p[i];
        for(unsigned k=0;k<8;k++)c=(c>>1)^((c&1)?UINT32_C(0xedb88320):0);
    }
    return ~c;
}
static int paths(const char *dir,char p[2][PATH_BYTES])
{
    if(!dir || !*dir)return -1;
    for(unsigned i=0;i<2;i++){
        int n=snprintf(p[i],PATH_BYTES,"%s/t64v-scores-%c.dat",dir,'a'+(int)i);
        if(n<0 || n>=PATH_BYTES)return -1;
    }
    return 0;
}
static void read_slot(const char *path,Slot *s)
{
    memset(s,0,sizeof(*s));
    FILE *fp=fopen(path,"rb");
    if(!fp){s->status=errno==ENOENT?0:-1;return;}
    size_t n=fread(s->image,1,sizeof(s->image),fp);
    int extra=fgetc(fp),error=ferror(fp);
    if(fclose(fp)!=0 || error){s->status=-1;return;}
    s->status=2;
    if(n!=sizeof(s->image) || extra!=EOF ||
       memcmp(s->image,"T6S1",4) ||
       !(s->sequence=get32(s->image+4)) ||
       get32(s->image+400)!=crc(s->image,400) ||
       t64v_original_score_eeprom_import_readonly_m415(s->image+8,392,s->decoded,388))return;
    s->status=1;
}
/* -2 no file, -1 invalid/ambiguous, else newest valid slot. */
static int choose(const Slot s[2])
{
    if(s[0].status<0 || s[1].status<0)return -1;
    if(s[0].status==1 && s[1].status==1){
        if(s[0].sequence==s[1].sequence)
            return memcmp(s[0].image,s[1].image,IMAGE_BYTES)?-1:0;
        return s[0].sequence>s[1].sequence?0:1;
    }
    if(s[0].status==1)return 0;
    if(s[1].status==1)return 1;
    return s[0].status==0 && s[1].status==0?-2:-1;
}
int t64v_session_save_defaults_m550(T64VRom *rom,T64VHighscoreSaveM524 *save)
{
    if(!rom || !save || !rom->file || !rom->fully_verified)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {save,sizeof(*save)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    uint8_t pointers[20],names[20];
    if(t64v_rom_read(rom,0x800482a0U-0x7ffff400U,pointers,sizeof(pointers)))return -1;
    for(unsigned i=0;i<5;i++){
        uint32_t a=get32(pointers+4*i);
        if(a<0x80000400U || a>0x8004e3acU ||
           t64v_rom_read(rom,a-0x7ffff400U,names+4*i,4))return -1;
    }
    T64VHighscoreSaveM524 next={0};
    if(t64v_original_score_eeprom_repair_m416(next.encoded,392,next.working,388,names,20))return -1;
    *save=next;return 0;
}
int t64v_session_save_load_m550(const char *dir,T64VHighscoreSaveM524 *save)
{
    char p[2][PATH_BYTES];Slot s[2];
    if(!save || paths(dir,p))return -1;
    read_slot(p[0],s);read_slot(p[1],s+1);
    int i=choose(s);
    if(i==-2)return 1;
    if(i<0)return -1;
    T64VHighscoreSaveM524 next={0};
    memcpy(next.working,s[i].decoded,388);memcpy(next.encoded,s[i].image+8,392);
    *save=next;return 0;
}
int t64v_session_save_store_m550(const char *dir,T64VHighscoreSaveM524 *save)
{
    char p[2][PATH_BYTES];Slot s[2],check;
    uint8_t decoded[388],image[IMAGE_BYTES];
    if(!save || paths(dir,p) || save->operation_flag!=2 || save->next_block ||
       t64v_original_score_eeprom_import_readonly_m415(save->encoded,392,decoded,388) ||
       memcmp(decoded,save->working,388))return -1;
    read_slot(p[0],s);read_slot(p[1],s+1);
    int i=choose(s),target;
    uint32_t sequence;
    if(i==-1)return -1;
    if(i==-2){sequence=1;target=0;}
    else {
        if(s[i].sequence==UINT32_MAX)return -1;
        sequence=s[i].sequence+1;target=1-i;
    }
    memcpy(image,"T6S1",4);put32(image+4,sequence);
    memcpy(image+8,save->encoded,392);put32(image+400,crc(image,400));
    FILE *fp=fopen(p[target],"wb");
    if(!fp)return -1;
    int failed=fwrite(image,1,sizeof(image),fp)!=sizeof(image);
    if(fflush(fp)!=0)failed=1;
    if(fclose(fp)!=0)failed=1;
    if(failed)return -1;
    read_slot(p[target],&check);
    if(check.status!=1 || memcmp(check.image,image,sizeof(image)) ||
       memcmp(check.decoded,save->working,388))return -1;
    save->next_block=0;save->operation_flag=0;return 0;
}

/* Stage the original option bytes in the same validated image as scores.
 * No filesystem write occurs here and every rejection leaves RAM untouched. */
int t64v_session_save_stage_options_m1002(T64VHighscoreSaveM524 *save,
    unsigned bio_reverse,uint32_t options)
{
    uint8_t decoded[388];
    uint32_t words[97],encoded[97];
    if(!save || bio_reverse>1U || options>255U || save->next_block ||
       (save->operation_flag!=0U && save->operation_flag!=2U) ||
       t64v_original_score_eeprom_import_readonly_m415(save->encoded,392,decoded,388) ||
       memcmp(decoded,save->working,388))return -1;
    int changed=decoded[4]!=(uint8_t)bio_reverse;
    decoded[4]=(uint8_t)bio_reverse;
    for(unsigned i=0;i<8;i++){
        uint8_t value=(uint8_t)((options>>i)&1U);
        changed|=decoded[8+i]!=value;
        decoded[8+i]=value;
    }
    if(!changed)return 0;
    for(unsigned i=0;i<97;i++)words[i]=get32(decoded+4*i);
    if(t64v_scene_data_word_encode(encoded,words,388,97))return -1;
    T64VHighscoreSaveM524 staged=*save;
    memcpy(staged.working,decoded,388);
    for(unsigned i=0;i<97;i++)put32(staged.encoded+4*i,encoded[i]);
    put32(staged.encoded+388,encoded[96]);
    uint8_t check[388];
    if(t64v_original_score_eeprom_import_readonly_m415(staged.encoded,392,check,388) ||
       memcmp(check,staged.working,388))return -1;
    staged.next_block=0;
    staged.operation_flag=2;
    *save=staged;
    return 1;
}


/* Caller owns a previously validated original score image. */
int t64v_session_save_score_m1003(const T64VHighscoreSaveM524 *save,
    unsigned category,unsigned mode,unsigned rank,T64VScoreRowM1003 *out)
{
    if(!save || !out || category>=3U || mode>=3U || rank>=5U)return -1;
    const T64VBoardBuffer regions[]={{save,sizeof(*save)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,2))return -1;
    const uint8_t *p=save->working+28U+120U*category+40U*mode+8U*rank;
    T64VScoreRowM1003 row={0};
    row.score=get32(p);
    memcpy(row.initials,p+4,3);
    row.level=p[7];
    *out=row;
    return 0;
}

int t64v_session_save_stage_defaults_m1003(T64VRom *rom,T64VHighscoreSaveM524 *save,
    unsigned all)
{
    uint8_t decoded[388],check[388];
    uint32_t words[97],encoded[97];
    if(!rom || !save || all>1U || save->next_block ||
       (save->operation_flag!=0U && save->operation_flag!=2U) ||
       t64v_original_score_eeprom_import_readonly_m415(save->encoded,392,decoded,388) ||
       memcmp(decoded,save->working,388))return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {save,sizeof(*save)}};
    if(!t64v_board_buffers_disjoint(regions,3))return -1;
    T64VHighscoreSaveM524 defaults;
    if(t64v_session_save_defaults_m550(rom,&defaults))return -1;
    const unsigned first=all?4U:28U;
    if(!memcmp(decoded+first,defaults.working+first,388U-first))return 0;
    memcpy(decoded+first,defaults.working+first,388U-first);
    for(unsigned i=0;i<97U;i++)words[i]=get32(decoded+4U*i);
    if(t64v_scene_data_word_encode(encoded,words,388,97))return -1;
    T64VHighscoreSaveM524 staged=*save;
    memcpy(staged.working,decoded,388);
    for(unsigned i=0;i<97U;i++)put32(staged.encoded+4U*i,encoded[i]);
    put32(staged.encoded+388,encoded[96]);
    if(t64v_original_score_eeprom_import_readonly_m415(staged.encoded,392,check,388) ||
       memcmp(check,staged.working,388))return -1;
    staged.next_block=0;staged.operation_flag=2;
    *save=staged;
    return 1;
}
