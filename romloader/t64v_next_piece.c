#include "t64v_next_piece.h"
#include "t64v_spawn_bridge.h"
#include "../src/recovered/board_rng.h"

/* Original N64 initial resident mapping:
 * resident VRAM = canonical owner ROM offset + 0x7FFFF400.
 */
#define T64V_RES_BIAS UINT32_C(0x7FFFF400)
#define T64V_RES_BEGIN UINT32_C(0x80000400)
#define T64V_RES_END UINT32_C(0x8004E3B0)
#define T64V_PIECE_ROOT UINT32_C(0x80045890)
#define T64V_MODE2_THRESHOLDS UINT32_C(0x80045910)
#define T64V_MODE1_SIZES UINT32_C(0x80045918)

/* MIPS-style signed SH truncation; output values are small but
 * piece counters wrap in the original N64 routine.
 */
static int16_t low16(int32_t value) {
    return (int16_t)(uint16_t)(uint32_t)value;
}

static int read_rom(T64VRom *rom,uint32_t resident,void *dst,size_t len) {
    if(resident<T64V_RES_BEGIN ||
       (uint64_t)resident+(uint64_t)len>T64V_RES_END)
        return T64V_ROM_ERR_BOUND;
    return t64v_rom_read(rom,resident-T64V_RES_BIAS,dst,len);
}

static int read_rom_u32(T64VRom *rom,uint32_t resident,uint32_t *value) {
    uint8_t bytes[4];
    int rc=read_rom(rom,resident,bytes,sizeof(bytes));
    if(rc!=T64V_ROM_OK) return rc;
    *value=((uint32_t)bytes[0]<<24)|((uint32_t)bytes[1]<<16)|
           ((uint32_t)bytes[2]<<8)|(uint32_t)bytes[3];
    return T64V_ROM_OK;
}

static int read_rom_u8(T64VRom *rom,uint32_t resident,uint8_t *value) {
    return read_rom(rom,resident,value,1);
}

static uint16_t rng_a(T64VNextPieceState *s) {
    return t64v_board_rng_a(&s->seed_a);
}

static uint32_t scale_rng(uint16_t random_value,uint32_t limit) {
    /* Source MIPS MULTU->MFLO and signed SRA by 16. All
     * results fit signed 32-bit for these original limit values.
     */
    return ((uint32_t)random_value*limit)>>16;
}

static int preview_extra_from_rom(T64VRom *rom,int16_t group,
                                  int16_t variant,int16_t *extra) {
    uint32_t family,flags;
    uint8_t value;
    int rc;
    if(group<1 || group>5 || variant<0) return T64V_ROM_ERR_BOUND;
    rc=read_rom_u32(rom,T64V_PIECE_ROOT+4U*(uint32_t)group,&family);
    if(rc!=T64V_ROM_OK) return rc;
    rc=read_rom_u32(rom,family+12U,&flags);
    if(rc!=T64V_ROM_OK) return rc;
    rc=read_rom_u8(rom,flags+(uint32_t)variant,&value);
    if(rc!=T64V_ROM_OK) return rc;
    *extra=(int16_t)((int32_t)value-1);
    return T64V_ROM_OK;
}

int t64v_next_piece_generate(T64VRom *rom,T64VNextPieceState *state) {
    T64VNextPieceState candidate;
    T64VSpawnFromRom placement={0};
    uint8_t table_value;
    uint16_t r;
    uint32_t roll;
    int32_t threshold;
    int rc;

    if(!rom || !state) return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file) return T64V_ROM_ERR_REVISION;
    if(state->board_width<=0 || state->board_width>20)
        return T64V_ROM_ERR_PARAM;
    candidate=*state;

    if(candidate.board_mode==2) {
        /* Original Bio-record branch (0x80015A58..0x80015AE0):
         * Read original per-record value only if its validity
         * byte is nonzero. A missing record uses 80 instead.
         */
        int32_t v=candidate.bio_record_valid?candidate.bio_record_value:80;
        if(v<20)v=20;
        if(v>120)v=120;
        threshold=5-((v-20)/20);
        if(candidate.global_invert) threshold=5-threshold;

        r=rng_a(&candidate);
        roll=scale_rng(r,10);
        if(threshold<(int32_t)roll) {
            candidate.preview_group=4;
        } else {
            rc=read_rom_u8(rom,T64V_MODE2_THRESHOLDS+
                           (uint32_t)threshold,&table_value);
            if(rc!=T64V_ROM_OK) return rc;
            if(roll<(uint32_t)table_value) {
                r=rng_a(&candidate);
                roll=scale_rng(r,5)+1U; /* group1..5 */
                if(roll<=3U) {
                    candidate.preview_group=(int16_t)roll;
                    candidate.preview_variant=0;
                } else if(roll==4U) {
                    candidate.preview_group=3;
                    candidate.preview_variant=1;
                } else {
                    uint32_t family,count;
                    rc=read_rom_u32(rom,T64V_PIECE_ROOT+5U*4U,&family);
                    if(rc!=T64V_ROM_OK) return rc;
                    rc=read_rom_u32(rom,family,&count);
                    if(rc!=T64V_ROM_OK) return rc;
                    candidate.preview_group=5;
                    candidate.preview_variant=low16((int32_t)count-1);
                }
            } else {
                uint32_t family,count;
                r=rng_a(&candidate);
                rc=read_rom_u32(rom,T64V_PIECE_ROOT+5U*4U,&family);
                if(rc!=T64V_ROM_OK) return rc;
                rc=read_rom_u32(rom,family,&count);
                if(rc!=T64V_ROM_OK) return rc;
                candidate.preview_group=5;
                /* MIPS MULTU, then -1, then arithmetic SRA 16.
                 * At random=0 this yields -1 (original unsafe
                 * variant, rejected later by our ROM shape guard).
                 */
                candidate.preview_variant=low16((int32_t)(
                               ((uint32_t)count*(uint32_t)r-1U)>>16));
                /* If r==0 the unsigned shift yields 65535, which
                 * becomes -1 on the original 16-bit SH; our strict
                 * ROM pointer guard rejects that invalid variant.
                 */
            }
        }
        candidate.preview_size=0;
    } else if(candidate.board_mode==1) {
        /* Original ROM byte table index from signed LH+ANDI 0x7F. */
        rc=read_rom_u8(rom,T64V_MODE1_SIZES+
                       ((uint32_t)(uint16_t)candidate.piece_counter&127U),
                       &table_value);
        if(rc!=T64V_ROM_OK) return rc;
        if(table_value==0U) candidate.preview_size=0;
        else if((table_value&1U)!=0U) candidate.preview_size=1;
        else candidate.preview_size=(rng_a(&candidate)&0x8000U)!=0U;
        candidate.preview_group=4;
    } else {
        candidate.preview_size=0;
        candidate.preview_group=4;
    }

    if(candidate.preview_group==4) {
        uint32_t family,count;
        rc=read_rom_u32(rom,T64V_PIECE_ROOT+4U*4U,&family);
        if(rc!=T64V_ROM_OK) return rc;
        rc=read_rom_u32(rom,family,&count);
        if(rc!=T64V_ROM_OK) return rc;
        r=rng_a(&candidate);
        candidate.preview_variant=low16((int32_t)scale_rng(r,count));
    }

    candidate.piece_counter=low16((int32_t)candidate.piece_counter+1);
    if(candidate.random_extra) {
        r=rng_a(&candidate);
        candidate.preview_extra=low16((int32_t)scale_rng(r,10));
    } else {
        rc=preview_extra_from_rom(rom,candidate.preview_group,
                                  candidate.preview_variant,
                                  &candidate.preview_extra);
        if(rc!=T64V_ROM_OK) return rc;
    }

    if(candidate.random_orientation) {
        r=rng_a(&candidate);
        candidate.preview_selector=(int16_t)(((uint32_t)r>>14)*2U&6U);
    } else {
        candidate.preview_selector=0;
    }

    placement.positions.board_width=candidate.board_width;
    placement.positions.special_height=candidate.special_height;
    placement.positions.preview_size=candidate.preview_size;
    placement.positions.preview_x=candidate.preview_x;
    placement.positions.preview_y=candidate.preview_y;
    placement.preview_group=candidate.preview_group;
    placement.preview_variant=candidate.preview_variant;
    placement.preview_selector=candidate.preview_selector;
    placement.alternate_tables=candidate.alternate_tables;
    rc=t64v_spawn_from_rom(rom,&placement,1);
    if(rc!=T64V_ROM_OK) return rc;
    candidate.preview_x=placement.positions.preview_x;
    candidate.preview_y=placement.positions.preview_y;
    *state=candidate;
    return T64V_ROM_OK;
}
