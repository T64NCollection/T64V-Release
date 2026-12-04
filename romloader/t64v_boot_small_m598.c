#include "t64v_boot_small_m598.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene_resource_small_converter_matrix_cosine.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <stdbool.h>
#if defined(T64V_VECTOR_COLOR_M923) && !defined(T64V_SCALAR_COLOR_M923) && \
    defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#if defined(__ARM_NEON)
#include <arm_neon.h>
#define M923_NEON 1
#elif defined(__SSE2__)
#include <emmintrin.h>
#define M923_SSE2 1
#endif
#endif
#if defined(M923_NEON) || defined(M923_SSE2)
#define M923_VECTOR 1
#endif
/* NEON floating-point arithmetic flushes subnormals and uses its
 * fixed rounding environment. Restrict the private vector route to a
 * provably normal-or-zero binary32 domain and compatible FP controls.
 * Public arbitrary-input transform retains its original scalar path. */
#if defined(T64V_VECTOR_TRANSFORM_M926) && !defined(T64V_SCALAR_TRANSFORM_M926) && \
    defined(__GNUC__) && !defined(__clang__) && !defined(__FAST_MATH__) && \
    FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MIN_EXP == -125 && \
    FLT_MAX_EXP == 128 && FLT_EVAL_METHOD == 0
#if defined(__ARM_NEON)
#include <arm_neon.h>
#define M926_NEON 1
#elif defined(__SSE2__)
#include <emmintrin.h>
#define M926_SSE2 1
#endif
#endif
#if defined(M926_NEON) || defined(M926_SSE2)
#define M926_VECTOR 1
_Static_assert(sizeof(float)==4,"binary32 required");
static int transform_environment_m926(void)
{
#ifdef M926_NEON
    uint32_t fpscr;
    __asm__ __volatile__("vmrs %0, fpscr":"=r"(fpscr));
    /* Round-to-nearest, no enabled FP exception traps. */
    return !(fpscr&UINT32_C(0x00c09f00));
#else
    unsigned csr=_mm_getcsr();
    return (csr&0x7f80U)==0x1f80U;
#endif
}
static int bounded_domain_m926(float f,uint32_t maximum)
{
    uint32_t bits;
    memcpy(&bits,&f,sizeof bits);bits&=UINT32_C(0x7fffffff);
    return !bits||(bits>=UINT32_C(0x37800000)&&bits<=maximum);
}
static int normal_domain_m926(float f)
{return bounded_domain_m926(f,UINT32_C(0x47800000));}
static int coefficient_domain_m926(float f)
{return bounded_domain_m926(f,UINT32_C(0x4b800000));}
/* coeff() uses an int16 DC predictor and AC amplitudes of at most
 * 15 bits. Both integer factors have magnitude <=32768. A validated
 * nonzero q in [2^-16,512] therefore produces a binary32 coefficient
 * in [2^-16,2^24] (or zero). Certify once before decoding an image/job,
 * not repeatedly in every transform. Never certify an unsafe matrix. */
static int certify_quantization_m926(int trim,const float q0[64],const float q1[64])
{
    if(trim!=2)return trim;
    for(unsigned i=0;i<64;i++)
        if(!bounded_domain_m926(q0[i],UINT32_C(0x44000000))||
           !bounded_domain_m926(q1[i],UINT32_C(0x44000000)))return 1;
    return 3;
}
#endif
#ifdef T64V_FUSED_COEFFICIENT_M927
#ifndef T64V_FUSED_BITS_M927
#define T64V_FUSED_BITS_M927 10
#endif
#if T64V_FUSED_BITS_M927 < 8 || T64V_FUSED_BITS_M927 > 10
#error M927 supports only eight through ten lookahead bits
#endif
enum { M927_BITS=T64V_FUSED_BITS_M927, M927_SIZE=1U<<M927_BITS };
#endif
typedef struct {
    uint32_t base[17],offset[17],limit[17],symbol[162];unsigned count;
#ifdef T64V_PREFIX_LOOKUP_M921
    /* Indexed by the next eight bits in raw encounter order. High byte
     * is consumed length, low byte is symbol index (255 = refusal).
     * Zero means no terminal decision within those eight bits. */
    uint16_t quick_m921[256];
#endif
#ifdef T64V_FUSED_COEFFICIENT_M927
    /* Short successful prefix + amplitude decisions. Zero is fallback. */
    uint32_t fused_m927[M927_SIZE];
#endif
} Prefix;
typedef struct {const uint8_t *data;size_t length,bit;} Bits;
#if defined(T64V_PRELOAD_RECOVERY_M936) && !defined(T64V_PRELOAD_CAP_M935)
#error M936 requires M935
#endif
#ifdef T64V_PRELOAD_RECOVERY_M936
/* Private status only. A prefix/amplitude decision ran out of available
 * bits; not proof that additional bits will complete a valid stream. */
enum { M936_EXHAUSTED = -9 };
#endif
/* The original stream visits each byte least-significant bit first.
 * Reverse only the bytes actually within the checked requested span,
 * then extract the requested bits in their original encounter order.
 * A small <=4-bit request uses the established scalar path. */
static unsigned reversed_byte(unsigned x)
{
    static const uint8_t nibble[16] = {
        0,8,4,12,2,10,6,14,1,9,5,13,3,11,7,15
    };
    return ((unsigned)nibble[x & 15U] << 4) | nibble[x >> 4];
}
static int bits(Bits *b,unsigned n,uint32_t *out)
{
#ifdef T64V_PRELOAD_RECOVERY_M936
    if(n>16||b->bit>b->length*8U)return -1;
    if(n>b->length*8U-b->bit)return M936_EXHAUSTED;
#else
    if(n>16||b->bit>b->length*8U||n>b->length*8U-b->bit)return -1;
#endif
    if (n<=4) {
        uint32_t v=0;
        for (unsigned i=0;i<n;i++,b->bit++)
            v=(v<<1)|((b->data[b->bit>>3]>>(b->bit&7U))&1U);
        *out=v;
        return 0;
    }
    const size_t pos=b->bit;
    const unsigned start=(unsigned)(pos&7U);
    const unsigned span=start+n;
    const size_t byte=pos>>3;
    uint32_t window=reversed_byte(b->data[byte])<<16;
    if (span>8) window|=reversed_byte(b->data[byte+1])<<8;
    if (span>16) window|=reversed_byte(b->data[byte+2]);
    *out=((window<<start)>>(24-n))&((UINT32_C(1)<<n)-1U);
    b->bit=pos+n;
    return 0;
}
#ifdef T64V_PREFIX_LOOKUP_M921
static int symbol_slow_m921(Bits *b,const Prefix *p,uint32_t *out)
#else
static int symbol(Bits *b,const Prefix *p,uint32_t *out)
#endif
{
    const size_t end = b->length * 8U;
#ifdef T64V_PRELOAD_RECOVERY_M936
    if(b->bit==end)return M936_EXHAUSTED;
#endif
    if (b->bit >= end) return -1;
    const size_t remaining = end - b->bit;
    const unsigned limit = remaining < 16 ? (unsigned)remaining : 16;
    uint32_t code = 0;
    for (unsigned l = 1; l <= limit; l++) {
        size_t bit = b->bit++;
        code = code*2U + ((b->data[bit >> 3] >> (bit & 7U)) & 1U);
        if(p->limit[l]==65535U||code>p->limit[l])continue;
        uint32_t i=p->base[l]+code-p->offset[l];
        if(i>=p->count)return -1;
        *out=p->symbol[i];return 0;
    }
#ifdef T64V_PRELOAD_RECOVERY_M936
    if(limit<16)return M936_EXHAUSTED;
#endif
    return -1;
}
#ifdef T64V_PREFIX_LOOKUP_M921
/* Construct from the decoded source tables, not a baked-in ROM table.
 * Replicate the existing unsigned arithmetic and first terminal test,
 * including malformed index refusal. The caller supplies <=162 symbols.
 * A zero entry forces the full original loop without consuming bits. */
static void prefix_quick_m921(Prefix *p)
{
    for(unsigned raw=0;raw<256;raw++){
        uint32_t code=0;
        uint16_t entry=0;
        for(unsigned l=1;l<=8;l++){
            code=code*2U+((raw>>(l-1U))&1U);
            if(p->limit[l]==65535U||code>p->limit[l])continue;
            uint32_t i=p->base[l]+code-p->offset[l];
            entry=(uint16_t)((l<<8)|(i<p->count&&i<162U?i:255U));
            break;
        }
        p->quick_m921[raw]=entry;
    }
}
#ifdef T64V_TEST_PREFIX_LOOKUP_M921
/* Test-only counters: attempts, quick success, quick refusal, slow path.
 * Separate DC and AC source-table groups. No timing-run instrumentation. */
static uint64_t quick_counts_m921[2][4];
void t64v_test_prefix_counts_m921(uint64_t out[8])
{memcpy(out,quick_counts_m921,sizeof quick_counts_m921);}
#define COUNT_QUICK_M921(i) (++quick_counts_m921[p->count==162][i])
#else
#define COUNT_QUICK_M921(i) ((void)0)
#endif
static int symbol(Bits *b,const Prefix *p,uint32_t *out)
{
    const size_t end=b->length*8U;
    if(b->bit<end&&end-b->bit>=8U){
        const size_t byte=b->bit>>3;
        const unsigned shift=(unsigned)(b->bit&7U);
        unsigned raw=(unsigned)b->data[byte]>>shift;
        if(shift)raw|=(unsigned)b->data[byte+1]<<(8U-shift);
        const unsigned entry=p->quick_m921[raw&255U];
        COUNT_QUICK_M921(0);
        if(entry){
            b->bit+=entry>>8;
            const unsigned index=entry&255U;
            if(index==255U){COUNT_QUICK_M921(2);return -1;}
            COUNT_QUICK_M921(1);
            *out=p->symbol[index];
            return 0;
        }
    }
    COUNT_QUICK_M921(3);
    return symbol_slow_m921(b,p,out);
}
#undef COUNT_QUICK_M921
#endif
static int amplitude(Bits *b,unsigned width,int *out)
{
    if(width>16)return -1;
    uint32_t v=0;
#ifdef T64V_PRELOAD_RECOVERY_M936
    int rc=bits(b,width,&v);if(rc)return rc;
#else
    if(bits(b,width,&v))return -1;
#endif
    *out=(int)v;
    if(width&&v<(1U<<(width-1))) *out-=(int)((1U<<width)-1U);
    return 0;
}
#ifdef T64V_FUSED_COEFFICIENT_M927
/* Traverse reachable terminal prefixes once, in encounter order. Do
 * not change acceptance of malformed tables: unsupported terminals
 * and any decision longer than the window use the original decoder. */
static void fused_visit_m927(Prefix *p,unsigned length,unsigned raw,uint32_t code)
{
    if(length&&p->limit[length]!=65535U&&code<=p->limit[length]){
        uint32_t index=p->base[length]+code-p->offset[length];
        if(index>=p->count||index>=162U)return;
        uint32_t sym=p->symbol[index];
        unsigned width=p->count==12?sym:sym&15U;
        if(sym>255U||width>M927_BITS-length)return;
        unsigned total=length+width;
        for(unsigned value=0;value<(1U<<width);value++){
            unsigned reversed=((reversed_byte(value&255U)<<8)|reversed_byte(value>>8))>>(16U-width);
            int amplitude_value=(int)value;
            if(width&&value<(1U<<(width-1U)))amplitude_value-=(int)((1U<<width)-1U);
            uint32_t entry=((uint32_t)(amplitude_value+512)<<12)|(total<<8)|sym;
            for(unsigned j=raw|(reversed<<length);j<M927_SIZE;j+=1U<<total)
                p->fused_m927[j]=entry;
        }
        return;
    }
    if(length==M927_BITS)return;
    fused_visit_m927(p,length+1,raw,code*2U);
    fused_visit_m927(p,length+1,raw|(1U<<length),code*2U+1U);
}
static void prefix_fused_m927(Prefix *p)
{
    memset(p->fused_m927,0,sizeof p->fused_m927);
    if(p->count==12||p->count==162)fused_visit_m927(p,0,0,0);
}
#ifdef T64V_TEST_FUSED_COEFFICIENT_M927
static uint64_t fused_counts_m927[2][2];
void t64v_test_fused_counts_m927(uint64_t out[4])
{memcpy(out,fused_counts_m927,sizeof fused_counts_m927);}
#define COUNT_FUSED_M927(i) (++fused_counts_m927[!dc][i])
#else
#define COUNT_FUSED_M927(i) ((void)0)
#endif
static int symbol_amplitude_m927(Bits *b,const Prefix *p,int dc,uint32_t *sym,int *value)
{
    size_t end=b->length*8U;
    if(b->bit<=end&&end-b->bit>=M927_BITS&&p->count==(dc?12U:162U)){
        size_t byte=b->bit>>3;
        unsigned shift=(unsigned)(b->bit&7U);
        unsigned raw=(unsigned)b->data[byte];
        if(shift+M927_BITS>8U)raw|=(unsigned)b->data[byte+1]<<8;
        if(shift+M927_BITS>16U)raw|=(unsigned)b->data[byte+2]<<16;
        uint32_t entry=p->fused_m927[(raw>>shift)&(M927_SIZE-1U)];
        if(entry){
            b->bit+=(entry>>8)&15U;
            *sym=entry&255U;
            *value=(int)(entry>>12)-512;
            COUNT_FUSED_M927(1);return 0;
        }
    }
    COUNT_FUSED_M927(0);
#ifdef T64V_PRELOAD_RECOVERY_M936
    int rc=symbol(b,p,sym);if(rc)return rc;
    rc=amplitude(b,dc?*sym:*sym&15U,value);if(rc)return rc;
#else
    if(symbol(b,p,sym)||amplitude(b,dc?*sym:*sym&15U,value))return -1;
#endif
    return 0;
}
#undef COUNT_FUSED_M927
#endif
static float as_float(uint32_t word){float f;memcpy(&f,&word,4);return f;}
/* Fixed image matrix only: reduce repeated exact angle products and
 * avoid the two generic recovered-table passes. No stored ROM words
 * beyond existing scalar constants; no global or persistent state. */
#if defined(T64V_MATRIX_PREP_M933) && !defined(T64V_ORIGINAL_MATRIX_M933) && \
    defined(__GNUC__) && !defined(__clang__) && !defined(__FAST_MATH__) && \
    FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MIN_EXP == -125 && \
    FLT_MAX_EXP == 128 && DBL_MANT_DIG == 53 && DBL_MIN_EXP == -1021 && \
    DBL_MAX_EXP == 1024 && FLT_EVAL_METHOD == 0 && \
    (defined(__ARM_NEON) || defined(__x86_64__))
#define M933_PREP 1
#include "../src/recovered/scene_resource_cosine_normal.h"
_Static_assert(sizeof(float)==4&&sizeof(double)==8,"IEEE words required");
static int matrix_environment_m933(void)
{
#ifdef __ARM_NEON
    uint32_t fpscr;
    __asm__ __volatile__("vmrs %0, fpscr":"=r"(fpscr));
    /* Scalar normal rounding, no exception enables, flush/default-NaN,
       vector length/stride or alternative half-precision controls. */
    return !(fpscr&UINT32_C(0x07f79f00));
#else
    unsigned csr;unsigned short cw;
    __asm__ __volatile__("stmxcsr %0":"=m"(csr));
    __asm__ __volatile__("fnstcw %0":"=m"(cw));
    return (csr&0xffc0U)==0x1f80U&&(cw&0x0c3fU)==0x003fU;
#endif
}
static int matrix_original_m933(float matrix[64])
{
    T64VOriginalResourceSmallConverterMatrix m={0};
    if(t64v_original_resource_small_converter_matrix_cosine(&m))return -1;
    for(unsigned i=0;i<8;i++)matrix[i]=as_float(0x3eb504f3U);
    for(unsigned i=0;i<56;i++)matrix[i+8]=as_float(m.float_table[i]);
    return 0;
}
static int matrix_generate_m933(float matrix[64])
{
    if(!matrix_environment_m933())return matrix_original_m933(matrix);
    /* (2*column+1)*(row+1) is an exact integer in [1,105].
       The original intervening binary32 conversions/adds/multiply
       are therefore exact. Only the final pi/16 multiply rounds.
       Repeated products have identical angles and helper outputs
       in the guarded stable FP environment. All operations that
       may set sticky FP flags still occur at least once. */
    uint8_t seen[106]={0};
    float cache[106],next[64];
    const volatile float pi_over_16=as_float(UINT32_C(0x3e490fdb));
    const volatile float half=0.5f;
    for(unsigned i=0;i<8;i++)next[i]=as_float(0x3eb504f3U);
    for(unsigned row=1;row<=7;row++)for(unsigned col=0;col<8;col++){
        unsigned key=(2*col+1)*row;
        if(!seen[key]){
            const volatile float product=(float)key;
            const volatile float angle=product*pi_over_16;
            float arg=angle;uint32_t a,v;
            memcpy(&a,&arg,sizeof a);
            if(t64v_original_resource_cosine_normal(a,&v))return -1;
            const volatile float helper=as_float(v);
            const volatile float scaled=helper*half;
            cache[key]=scaled;seen[key]=1;
        }
        next[8*row+col]=cache[key];
    }
    memcpy(matrix,next,sizeof next);return 0;
}
#endif

static void words(const uint8_t *bytes, uint32_t *out, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        out[i] = t64v_read_be32(bytes + 4*i);
}

/* M935 is an offline experiment for the exact SHA-verified revision.
 * M934 measured every original stream's consumed extent below 32 KiB.
 * This is not an on-disk length or a general compressed-format limit.
 * Keep the original 512 KiB default; no automatic retries on errors. */
#ifdef T64V_PRELOAD_CAP_M935
#define IMAGE_STREAM_CAP 32768U
#else
#define IMAGE_STREAM_CAP 524288U
#endif
#if defined(T64V_PRELOAD_RECOVERY_M936) && defined(T64V_TEST_PRELOAD_RECOVERY_M936)
/* Private fixture only, never present in an uninstrumented build. */
static size_t initial_limit_m936=IMAGE_STREAM_CAP;
#endif

static int image_limit(T64VRom *rom, uint32_t handle, int game, uint32_t *limit)
{
    enum { ROWS = 12, ROW_BYTES = 31 * 4 };
    const uint32_t bias = 0x7ffff400U;
#ifdef T64V_DIRECTORY_GUARD_M934
    /* Optional revision-specific structural checks. Still require the
     * normal authenticated reader; these checks do not authenticate
     * arbitrary replacement data or prove exact compressed lengths. */
    if(!handle||(handle&3U)||handle>rom->length||rom->length-handle<8U)
        return -1;
#endif
    uint8_t pointers[4 * ROWS];
    uint8_t bytes[128 * ROWS];
    uint32_t offsets[ROWS], first = UINT32_MAX, last = 0;
    if (t64v_rom_read(rom, 0x80041d10U - bias, pointers, sizeof pointers))
        return -1;
    words(pointers, offsets, ROWS);
    for (unsigned i = 0; i < ROWS; i++) {
#ifdef T64V_DIRECTORY_GUARD_M934
        if(offsets[i]<bias)return -1;
#endif
        offsets[i] -= bias;
#ifdef T64V_DIRECTORY_GUARD_M934
        uint32_t off=offsets[i],directory=0x80041d10U-bias;
        if((off&3U)||off>rom->length||rom->length-off<ROW_BYTES||
           (off<directory+sizeof pointers&&directory<off+ROW_BYTES))return -1;
        for(unsigned j=0;j<i;j++)
            if(off<offsets[j]+ROW_BYTES&&offsets[j]<off+ROW_BYTES)return -1;
#endif
        if (offsets[i] < first) first = offsets[i];
        if (offsets[i] > last) last = offsets[i];
    }
    /* Adjacent rows on the verified image fit in one bounded read.
     * Scattered row addresses still work through the per-row path. */
    uint64_t span = (uint64_t)last - first + ROW_BYTES;
    int grouped = span <= sizeof bytes;
    if (grouped && t64v_rom_read(rom, first, bytes, (size_t)span))
        return -1;

    int found = 0;
    uint32_t end = rom->length;
    for (unsigned i = 0; i < ROWS; i++) {
        const uint8_t *row = bytes;
        if (grouped)
            row = bytes + (offsets[i] - first);
        else if (t64v_rom_read(rom, offsets[i], bytes, ROW_BYTES))
            return -1;
        /* Every fourth row also appears in the title handle list. */
        for (unsigned j = 0; j < ROW_BYTES; j += 4) {
            uint32_t candidate = t64v_read_be32(row + j);
#ifdef T64V_DIRECTORY_GUARD_M934
            if(!candidate||(candidate&3U)||candidate>rom->length||
               rom->length-candidate<8U)return -1;
#endif
            if (candidate == handle && (game || i % 4 == 3))
                found = 1;
            if (candidate > handle && candidate < end)
                end = candidate;
        }
    }
    if (!found || handle >= end) return -1;
#ifdef T64V_DIRECTORY_GUARD_M934
    if(end-handle<8U)return -1;
#endif
    *limit = end;
    return 0;
}

static void prefix(const uint8_t *bytes, unsigned count, Prefix *p)
{
    p->count = count;
    words(bytes, p->base, 17);
    words(bytes + 68, p->offset, 17);
    words(bytes + 136, p->limit, 17);
    words(bytes + 204, p->symbol, count);
#ifdef T64V_PREFIX_LOOKUP_M921
    prefix_quick_m921(p);
#endif
#ifdef T64V_FUSED_COEFFICIENT_M927
    prefix_fused_m927(p);
#endif
}

#ifdef T64V_CODEC_REUSE_M928
enum { M928_TABLE_BYTES=0x80042eb8U-0x800422b0U };
struct T64VCodecM928 {
    Prefix dc[2],ac[2];
    float q[2][64];
    uint32_t zig[64],dither[16];
    uint8_t raw[M928_TABLE_BYTES];
    int valid;
};
static int codec_parse_m928(const uint8_t bytes[M928_TABLE_BYTES],
    Prefix dc[2],Prefix ac[2],float q[2][64],uint32_t zig[64],uint32_t dither[16])
{
    const uint32_t start=0x800422b0U;
#else
static int codec_tables(T64VRom *rom, Prefix dc[2], Prefix ac[2],
    float q[2][64], uint32_t zig[64], uint32_t dither[16])
{
    const uint32_t start = 0x800422b0U;
    uint8_t bytes[0x80042eb8U - 0x800422b0U];
    if (t64v_rom_read(rom, start - 0x7ffff400U, bytes, sizeof bytes))
        return -1;
#endif
    prefix(bytes + (0x800424b0U - start), 12, &dc[0]);
    prefix(bytes + (0x800425c0U - start), 12, &dc[1]);
    prefix(bytes + (0x800426d0U - start), 162, &ac[0]);
    prefix(bytes + (0x80042a24U - start), 162, &ac[1]);
    words(bytes + (0x80042d78U - start), zig, 64);
    words(bytes + (0x80042e78U - start), dither, 16);
    for (unsigned j = 0; j < 2; j++)
        for (unsigned i = 0; i < 64; i++)
            q[j][i] = as_float(t64v_read_be32(bytes + j*256 + 4*i));
    return 0;
}
#ifdef T64V_CODEC_REUSE_M928
/* Original incremental APIs continue to own their independent tables.
 * Keep their read/parse semantics and do not borrow a context. */
#ifdef T64V_INCREMENTAL_IMAGE_M896
static int codec_tables(T64VRom *rom, Prefix dc[2], Prefix ac[2],
    float q[2][64], uint32_t zig[64], uint32_t dither[16])
{
    uint8_t bytes[M928_TABLE_BYTES];
    if(t64v_rom_read(rom,0x800422b0U-0x7ffff400U,bytes,sizeof bytes))return -1;
    return codec_parse_m928(bytes,dc,ac,q,zig,dither);
}
#endif
#endif
typedef struct {
    unsigned ac_rows;
    bool first_column_only;
} CoefficientShape;

static int coeff(Bits *b,const Prefix *dc,const Prefix *ac,const float q[64],
    const uint32_t zig[64],int16_t *predict,float c[64],CoefficientShape *shape)
{
    uint32_t sym;int v;
#ifdef T64V_PRELOAD_RECOVERY_M936
    int rc;
#ifdef T64V_FUSED_COEFFICIENT_M927
    rc=symbol_amplitude_m927(b,dc,1,&sym,&v);if(rc)return rc;
#else
    rc=symbol(b,dc,&sym);if(rc)return rc;
    rc=amplitude(b,sym,&v);if(rc)return rc;
#endif
#else
#ifdef T64V_FUSED_COEFFICIENT_M927
    if(symbol_amplitude_m927(b,dc,1,&sym,&v))return -1;
#else
    if(symbol(b,dc,&sym)||amplitude(b,sym,&v))return -1;
#endif
#endif
    *predict=(int16_t)(uint16_t)((int)*predict+v);
    memset(c,0,64*sizeof(*c));c[0]=q[0]*(float)*predict;
    unsigned pos=1, highest_index=0, used_indices=0;
    while(pos<64){
#ifdef T64V_PRELOAD_RECOVERY_M936
#ifdef T64V_FUSED_COEFFICIENT_M927
        rc=symbol_amplitude_m927(b,ac,0,&sym,&v);if(rc)return rc;
#else
        rc=symbol(b,ac,&sym);if(rc)return rc;
        rc=amplitude(b,sym&15U,&v);if(rc)return rc;
#endif
#else
#ifdef T64V_FUSED_COEFFICIENT_M927
        if(symbol_amplitude_m927(b,ac,0,&sym,&v))return -1;
#else
        if(symbol(b,ac,&sym)||amplitude(b,sym&15U,&v))return -1;
#endif
#endif
        unsigned run=sym>>4;
        if(!run&&!v)break;
        if(run>=64-pos)return -1;
        pos+=run;
        unsigned index=zig[pos++];
        used_indices |= index;
        if (index > highest_index) highest_index = index;
        c[index]=q[index]*(float)v;
    }
    /* Zero marks an end-of-block immediately after the DC coefficient. */
    shape->ac_rows = pos == 1 ? 0 : highest_index/8 + 1;
    shape->first_column_only = (used_indices & 7U) == 0;
    return 0;
}
static int matrix_is_finite(const float matrix[64])
{
#ifdef M926_VECTOR
    int vector=transform_environment_m926();
#endif
    for (unsigned i = 0; i < 64; i++) {
        if (!isfinite(matrix[i])) return 0;
#ifdef M926_VECTOR
        if(vector&&!normal_domain_m926(matrix[i]))vector=0;
#endif
    }
#ifdef M926_VECTOR
    if(vector)return 2; /* Still finite; eligible for guarded SIMD. */
#endif
    return 1;
}

static int round_sample(float sum, int16_t *sample)
{
    float v = sum < 0 ? sum - 0.5f : sum + 0.5f;
    if (!isfinite(v) || v < -32768.0f || v >= 32768.0f) return -1;
    *sample = (int16_t)(int)v;
    return 0;
}

/* The image matrix has the same DC scale at all eight positions.
 * Preserve the two rounded products of the separable transform. */
static int transform_dc(float dc, float scale, int16_t out[64])
{
    const volatile float horizontal = dc * scale;
    const volatile float sum = horizontal * scale;
    int16_t sample;
    if (round_sample(sum, &sample)) return -1;
    for (unsigned i = 0; i < 64; i++) out[i] = sample;
    return 0;
}

/* When only column zero has coefficients, the image matrix's uniform
 * horizontal DC scale produces the same sample across each output row. */
static int transform_column(const float matrix[64], const float c[64],
    unsigned rows, int16_t out[64])
{
    float horizontal[8];
    int16_t samples[8];
    for (unsigned k = 0; k < rows; k++) horizontal[k] = c[8*k] * matrix[0];
    for (unsigned y = 0; y < 8; y++) {
        const volatile float first = horizontal[0] * matrix[y];
        float sum = first;
        for (unsigned k = 1; k < rows; k++) {
            const volatile float product = horizontal[k] * matrix[8*k+y];
            sum += product;
        }
        if (round_sample(sum, &samples[y])) return -1;
    }
    for (unsigned y = 0; y < 8; y++)
        for (unsigned x = 0; x < 8; x++) out[8*y+x] = samples[y];
    return 0;
}

/* GCC with native float evaluation can disable fusion without spilling
 * every product. Other compilers still round through a volatile float. */
#if defined(__GNUC__) && !defined(__clang__) && FLT_EVAL_METHOD == 0
#define T64V_ROUNDED_PRODUCT const float
__attribute__((optimize("fp-contract=off")))
#else
#define T64V_ROUNDED_PRODUCT const volatile float
#endif
/* Keep the rounded products and their addition order. With a finite matrix,
 * trailing zero coefficients can affect only the sign of a zero result. */
#ifdef M926_VECTOR
static int transform_scalar_m926(const float matrix[64], const float c[64], int16_t out[64],
#else
static int transform(const float matrix[64], const float c[64], int16_t out[64],
#endif
    int trim_zeros, unsigned row_limit)
{
    float temp[64];
    int16_t next[64];
    unsigned rows = trim_zeros ? 0 : 8;
    for (unsigned y = 0; y < row_limit; y++) {
        const float *row = c + 8*y;
        unsigned width = 8;
        if (trim_zeros) {
            while (width && row[width - 1] == 0.0f) width--;
            if (!width) {
                memset(temp + 8*y, 0, 8*sizeof(*temp));
                continue;
            }
            rows = y + 1;
        }
        float *target = temp + 8*y;
        for (unsigned x = 0; x < 8; x++)
            target[x] = row[0]*matrix[x];
        for (unsigned k = 1; k < width; k++)
            for (unsigned x = 0; x < 8; x++) {
                T64V_ROUNDED_PRODUCT product = row[k]*matrix[8*k+x];
                target[x] += product;
            }
    }
    if (!rows) {
        memset(out, 0, sizeof(next));
        return 0;
    }
    for (unsigned y = 0; y < 8; y++) {
        float sums[8];
        for (unsigned x = 0; x < 8; x++)
            sums[x] = temp[x]*matrix[y];
        for (unsigned k = 1; k < rows; k++)
            for (unsigned x = 0; x < 8; x++) {
                T64V_ROUNDED_PRODUCT product = temp[8*k+x]*matrix[8*k+y];
                sums[x] += product;
            }
        for (unsigned x = 0; x < 8; x++) {
            if (round_sample(sums[x], &next[8*y+x])) return -1;
        }
    }
    memcpy(out, next, sizeof(next));
    return 0;
}

#if defined(T64V_INTEGER_ROUND_M942) && (!defined(T64V_VECTOR_TRANSFORM_M926) || !defined(T64V_VECTOR_ROUND_M939))
#error M942 requires M926 and M939
#endif
#if defined(T64V_VECTOR_SHORTCUT_M940) && (!defined(T64V_VECTOR_TRANSFORM_M926) || !defined(T64V_VECTOR_ROUND_M939))
#error M940 requires M926 and M939
#endif
#if defined(T64V_VECTOR_ROUND_M939) && !defined(T64V_VECTOR_TRANSFORM_M926)
#error M939 requires M926
#endif
#ifdef M926_VECTOR
#ifdef M926_NEON
typedef float32x4_t M926Float4;
#define M926_LOAD(p) vld1q_f32(p)
#define M926_STORE(p,v) vst1q_f32(p,v)
#define M926_MUL(a,b) vmulq_n_f32(a,b)
#define M926_ADD(a,b) vaddq_f32(a,b)
#else
typedef __m128 M926Float4;
#define M926_LOAD(p) _mm_loadu_ps(p)
#define M926_STORE(p,v) _mm_storeu_ps(p,v)
#define M926_MUL(a,b) _mm_mul_ps(a,_mm_set1_ps(b))
#define M926_ADD(a,b) _mm_add_ps(a,b)
#endif
#if defined(T64V_VECTOR_ROUND_M939) && !defined(T64V_SCALAR_ROUND_M939)
/* The certified M926 domain and stable nearest/no-trap environment
 * also cover the final +/-0.5 rounding adjustment. Check every
 * adjusted lane BEFORE conversion; negative zero uses +0.5, just
 * like round_sample. No saturation substitutes for a refusal.
 * The caller retains its complete-block transactional scratch. */
#if defined(T64V_INTEGER_ROUND_M942) && !defined(T64V_FLOAT_ROUND_M942)
#define M942_ROUND 1
/* For IEEE binary32, the sign-cleared encoding orders magnitudes.
 * After signed-half adjustment, the largest permitted magnitude word
 * is 0x46ffffff for positives, 0x47000000 for negatives (inclusive).
 * NaNs and infinities exceed both bounds. No conversion before all
 * lanes pass. Selecting -0.5 for negative zero instead of +0.5 still
 * yields exactly integer zero, with no change to sample/refusal.
 * The M926 certificate and FP-environment guard remain mandatory;
 * we make no claim about sticky FP flags or internal signed zero. */
#ifdef M926_NEON
static inline float32x4_t adjust4_m942(float32x4_t v)
{
    uint32x4_t sign=vandq_u32(vreinterpretq_u32_f32(v),vdupq_n_u32(UINT32_C(0x80000000)));
    return vaddq_f32(v,vreinterpretq_f32_u32(vorrq_u32(sign,vdupq_n_u32(UINT32_C(0x3f000000)))));
}
static inline uint32x4_t bad4_m942(float32x4_t v)
{
    uint32x4_t bits=vreinterpretq_u32_f32(v);
    uint32x4_t mag=vandq_u32(bits,vdupq_n_u32(UINT32_C(0x7fffffff)));
    uint32x4_t max=vaddq_u32(vdupq_n_u32(UINT32_C(0x46ffffff)),vshrq_n_u32(bits,31));
    return vcgtq_u32(mag,max);
}
#else
static inline __m128 adjust4_m942(__m128 v)
{
    __m128i sign=_mm_and_si128(_mm_castps_si128(v),_mm_set1_epi32(INT32_MIN));
    return _mm_add_ps(v,_mm_castsi128_ps(_mm_or_si128(sign,_mm_set1_epi32(0x3f000000))));
}
static inline __m128i bad4_m942(__m128 v)
{
    __m128i bits=_mm_castps_si128(v);
    __m128i mag=_mm_and_si128(bits,_mm_set1_epi32(INT32_MAX));
    __m128i max=_mm_add_epi32(_mm_set1_epi32(0x46ffffff),_mm_srli_epi32(bits,31));
    /* Both operands are nonnegative signed 32-bit integers. */
    return _mm_cmpgt_epi32(mag,max);
}
#endif
#endif
static int round8_m939(M926Float4 lo,M926Float4 hi,int16_t out[8])
{
#ifdef M926_NEON
#ifdef M942_ROUND
    lo=adjust4_m942(lo);hi=adjust4_m942(hi);
    uint32x4_t bad=vorrq_u32(bad4_m942(lo),bad4_m942(hi));
    uint32x2_t halves=vorr_u32(vget_low_u32(bad),vget_high_u32(bad));
    if(vget_lane_u32(halves,0)|vget_lane_u32(halves,1))return -1;
#else
    const float32x4_t zero=vdupq_n_f32(0.0f),half=vdupq_n_f32(0.5f),minus=vdupq_n_f32(-0.5f);
    lo=vaddq_f32(lo,vbslq_f32(vcltq_f32(lo,zero),minus,half));
    hi=vaddq_f32(hi,vbslq_f32(vcltq_f32(hi,zero),minus,half));
    const float32x4_t low=vdupq_n_f32(-32768.0f),high=vdupq_n_f32(32768.0f);
    uint32x4_t good=vandq_u32(vandq_u32(vcgeq_f32(lo,low),vcltq_f32(lo,high)),
                            vandq_u32(vcgeq_f32(hi,low),vcltq_f32(hi,high)));
    uint32x2_t halves=vand_u32(vget_low_u32(good),vget_high_u32(good));
    if((vget_lane_u32(halves,0)&vget_lane_u32(halves,1))!=UINT32_MAX)return -1;
#endif
    /* All conversions now fit signed 16-bit, so non-saturating
       narrowing is exact. VCVT truncates toward zero. */
    vst1q_s16(out,vcombine_s16(vmovn_s32(vcvtq_s32_f32(lo)),vmovn_s32(vcvtq_s32_f32(hi))));
#else
#ifdef M942_ROUND
    lo=adjust4_m942(lo);hi=adjust4_m942(hi);
    if(_mm_movemask_ps(_mm_castsi128_ps(_mm_or_si128(bad4_m942(lo),bad4_m942(hi)))))return -1;
#else
    const __m128 zero=_mm_setzero_ps(),half=_mm_set1_ps(0.5f),sign=_mm_set1_ps(-0.0f);
    lo=_mm_add_ps(lo,_mm_or_ps(half,_mm_and_ps(_mm_cmplt_ps(lo,zero),sign)));
    hi=_mm_add_ps(hi,_mm_or_ps(half,_mm_and_ps(_mm_cmplt_ps(hi,zero),sign)));
    const __m128 low=_mm_set1_ps(-32768.0f),high=_mm_set1_ps(32768.0f);
    __m128 good=_mm_and_ps(_mm_and_ps(_mm_cmpge_ps(lo,low),_mm_cmplt_ps(lo,high)),
                           _mm_and_ps(_mm_cmpge_ps(hi,low),_mm_cmplt_ps(hi,high)));
    if(_mm_movemask_ps(good)!=15)return -1;
#endif
    _mm_storeu_si128((__m128i *)(void *)out,_mm_packs_epi32(_mm_cvttps_epi32(lo),_mm_cvttps_epi32(hi)));
#endif
    return 0;
}
#define M939_ROUND 1
#endif
#if defined(M939_ROUND) && defined(T64V_VECTOR_SHORTCUT_M940) && !defined(T64V_SCALAR_SHORTCUT_M940)
#define M940_SHORTCUTS 1
#ifdef T64V_TEST_VECTOR_SHORTCUT_M940
static uint64_t shortcut_counts_m940[4];
void t64v_test_shortcut_counts_m940(uint64_t out[4])
{memcpy(out,shortcut_counts_m940,sizeof shortcut_counts_m940);}
#define COUNT_SHORT_M940(i) (++shortcut_counts_m940[i])
#else
#define COUNT_SHORT_M940(i) ((void)0)
#endif
static void fill_row_m940(int16_t *out,int16_t sample)
{
#ifdef M926_NEON
    vst1q_s16(out,vdupq_n_s16(sample));
#else
    _mm_storeu_si128((__m128i *)(void *)out,_mm_set1_epi16(sample));
#endif
}
/* Preserve the scalar DC rounding sequence. Only the repeated output
 * stores are specialized. Both shortcuts use the same per-image
 * certificate and per-step environment recheck as general M926/M939. */
static int shortcut_dc_m940(float dc,float scale,int16_t out[64],int trim)
{
    if(trim!=3){COUNT_SHORT_M940(1);return transform_dc(dc,scale,out);}
    COUNT_SHORT_M940(0);
    const volatile float horizontal=dc*scale,sum=horizontal*scale;
    int16_t sample;
    if(round_sample(sum,&sample))return -1;
    for(unsigned y=0;y<8;y++)fill_row_m940(out+8*y,sample);
    return 0;
}
__attribute__((optimize("fp-contract=off")))
static int shortcut_column_m940(const float matrix[64],const float c[64],
    unsigned rows,int16_t out[64],int trim)
{
    if(rows<1||rows>8)return -1;
    if(trim!=3){COUNT_SHORT_M940(3);return transform_column(matrix,c,rows,out);}
    COUNT_SHORT_M940(2);
    /* Same horizontal rounding as transform_column. Eight independent
       vertical output rows are now lanes, rather than eight x positions.
       Keep k-order and separate rounded multiply and add. */
    const float h0=c[0]*matrix[0];
    M926Float4 lo=M926_MUL(M926_LOAD(matrix),h0);
    M926Float4 hi=M926_MUL(M926_LOAD(matrix+4),h0);
    for(unsigned k=1;k<rows;k++){
        const float h=c[8*k]*matrix[0];
        M926Float4 a=M926_MUL(M926_LOAD(matrix+8*k),h);
        M926Float4 b=M926_MUL(M926_LOAD(matrix+8*k+4),h);
        lo=M926_ADD(lo,a);hi=M926_ADD(hi,b);
    }
    int16_t samples[8];
    if(round8_m939(lo,hi,samples))return -1;
    for(unsigned y=0;y<8;y++)fill_row_m940(out+8*y,samples[y]);
    return 0;
}
#undef COUNT_SHORT_M940
#endif
/* Nonzero matrix inputs in [2^-16,2^16] magnitude, coefficients
 * in [2^-16,2^24], hence all are multiples of 2^-39. Rounded
 * binary32 products/adds preserve that grid or coarsen it.
 * First-pass products/sums are multiples of 2^-78, magnitude
 * <=2^43. Second-pass products/sums are multiples of 2^-117,
 * magnitude <=2^62. No nonzero intermediate
 * is subnormal or infinite. Keep per-lane product/add order,
 * scalar round_sample, and transactional output exactly as before. */
__attribute__((optimize("fp-contract=off")))
static int transform_vector_m926(const float matrix[64],const float c[64],int16_t out[64],
    unsigned row_limit)
{
    float temp[64];
    int16_t next[64];
    unsigned rows=0;
    for(unsigned y=0;y<row_limit;y++){
        const float *row=c+8*y;
        unsigned width=8;
        while(width&&row[width-1]==0.0f)width--;
        if(!width){memset(temp+8*y,0,8*sizeof(float));continue;}
        rows=y+1;
        M926Float4 lo=M926_MUL(M926_LOAD(matrix),row[0]);
        M926Float4 hi=M926_MUL(M926_LOAD(matrix+4),row[0]);
        for(unsigned k=1;k<width;k++){
            M926Float4 p=M926_MUL(M926_LOAD(matrix+8*k),row[k]);
            M926Float4 q=M926_MUL(M926_LOAD(matrix+8*k+4),row[k]);
            lo=M926_ADD(lo,p);hi=M926_ADD(hi,q);
        }
        M926_STORE(temp+8*y,lo);M926_STORE(temp+8*y+4,hi);
    }
    if(!rows){memset(out,0,sizeof next);return 0;}
    for(unsigned y=0;y<8;y++){
        M926Float4 lo=M926_MUL(M926_LOAD(temp),matrix[y]);
        M926Float4 hi=M926_MUL(M926_LOAD(temp+4),matrix[y]);
        for(unsigned k=1;k<rows;k++){
            M926Float4 p=M926_MUL(M926_LOAD(temp+8*k),matrix[8*k+y]);
            M926Float4 q=M926_MUL(M926_LOAD(temp+8*k+4),matrix[8*k+y]);
            lo=M926_ADD(lo,p);hi=M926_ADD(hi,q);
        }
#ifdef M939_ROUND
        if(round8_m939(lo,hi,next+8*y))return -1;
#else
        float sums[8];M926_STORE(sums,lo);M926_STORE(sums+4,hi);
        for(unsigned x=0;x<8;x++)if(round_sample(sums[x],&next[8*y+x]))return -1;
#endif
    }
    memcpy(out,next,sizeof next);return 0;
}
#undef M926_LOAD
#undef M926_STORE
#undef M926_MUL
#undef M926_ADD
#ifdef T64V_TEST_VECTOR_TRANSFORM_M926
static uint64_t transform_counts_m926[2];
void t64v_test_transform_counts_m926(uint64_t out[2])
{memcpy(out,transform_counts_m926,sizeof transform_counts_m926);}
#define COUNT_TRANSFORM_M926(i) (++transform_counts_m926[i])
#else
#define COUNT_TRANSFORM_M926(i) ((void)0)
#endif
static int transform(const float matrix[64],const float c[64],int16_t out[64],
    int trim_zeros,unsigned row_limit)
{
    if(trim_zeros>=2&&row_limit<=8){
        unsigned i=0;
        if(trim_zeros==3)i=row_limit*8;
        else for(;i<row_limit*8;i++)if(!coefficient_domain_m926(c[i]))break;
        if(i==row_limit*8){
            COUNT_TRANSFORM_M926(1);
            return transform_vector_m926(matrix,c,out,row_limit);
        }
    }
    COUNT_TRANSFORM_M926(0);
    return transform_scalar_m926(matrix,c,out,trim_zeros!=0,row_limit);
}
#undef COUNT_TRANSFORM_M926
#endif
#undef T64V_ROUNDED_PRODUCT

int t64v_boot_small_transform_m598(const float matrix[64], const float c[64], int16_t out[64])
{
    if (!matrix || !c || !out) return -1;
#ifdef M926_VECTOR
    return transform_scalar_m926(matrix,c,out,matrix_is_finite(matrix)!=0,8);
#else
    return transform(matrix, c, out, matrix_is_finite(matrix), 8);
#endif
}
static unsigned channel(int32_t value)
{
    if (value < 0) return 0;
    unsigned scaled = (uint32_t)value >> 15;
    return scaled > 31 ? 31U : scaled;
}

static int dither_is_valid(const uint32_t dither[16])
{
    for (unsigned i = 0; i < 16; i++)
        if (dither[i] > 65535U) return 0;
    return 1;
}

static void store_color(uint8_t *out, int16_t y, uint32_t dither,
    int32_t red, int32_t green, int32_t blue)
{
    /* Luma plus dither is below 135 million in magnitude. Each chroma
       offset is below 239 million for signed 16-bit plane samples. */
    int32_t luma = ((int32_t)y + 128) * 4096 + (int32_t)dither;
    unsigned pixel = (channel(luma + red) << 11) |
                     (channel(luma + green) << 6) |
                     (channel(luma + blue) << 1) | 1U;
    out[0] = pixel >> 8;
    out[1] = pixel;
}

#ifdef M923_VECTOR
static void color_scalar_m923(const int16_t planes[384], const uint32_t dither[16],
#else
static void color(const int16_t planes[384], const uint32_t dither[16],
#endif
    uint8_t *out, size_t stride)
{
    /* Each chroma sample covers a 2x2 square. Use its three offsets
       for both adjacent pixels on both rows. */
    for (unsigned y = 0; y < 16; y += 2) {
        const int16_t *luma_row = planes + (y/8)*128 + (y%8)*8;
        const uint32_t *dither_row = dither + (y%4)*4;
        uint8_t *row = out + y*stride;
        unsigned uv = (y/2)*8;
        for (unsigned x = 0; x < 16; x += 2, uv++) {
            const int16_t *luma = luma_row + (x/8)*64 + x%8;
            const uint32_t *d = dither_row + x%4;
            uint8_t *pixel = row + 2*x;
            int32_t cb = planes[256 + uv];
            int32_t cr = planes[320 + uv];
            int32_t red = 5743 * cr;
            int32_t green = -1409 * cb - 2924 * cr;
            int32_t blue = 7257 * cb - 5 * cr;
            store_color(pixel, luma[0], d[0], red, green, blue);
            store_color(pixel + 2, luma[1], d[1], red, green, blue);
            store_color(pixel + stride, luma[8], d[4], red, green, blue);
            store_color(pixel + stride + 2, luma[9], d[5], red, green, blue);
        }
    }
}

#ifdef M923_VECTOR
/* Each four chroma samples cover eight adjacent luma samples on two
 * rows. All arithmetic fits signed 32 bits for the full int16 plane
 * domain and validated 16-bit dither. Clamp after a signed shift;
 * negative results saturate to zero, exactly as channel(). */
#ifdef M923_NEON
static uint16x8_t channel8_m923(int32x4_t lo,int32x4_t hi)
{
    return vminq_u16(vcombine_u16(vqshrun_n_s32(lo,15),vqshrun_n_s32(hi,15)),vdupq_n_u16(31));
}
static void color_row_m923(const int16_t *luma,int32x4_t d,
    int32x4x2_t r,int32x4x2_t g,int32x4x2_t b,uint8_t *out)
{
    int16x8_t y=vld1q_s16(luma);
    int32x4_t lo=vaddq_s32(vshll_n_s16(vget_low_s16(y),12),d);
    int32x4_t hi=vaddq_s32(vshll_n_s16(vget_high_s16(y),12),d);
    uint16x8_t red=channel8_m923(vaddq_s32(lo,r.val[0]),vaddq_s32(hi,r.val[1]));
    uint16x8_t green=channel8_m923(vaddq_s32(lo,g.val[0]),vaddq_s32(hi,g.val[1]));
    uint16x8_t blue=channel8_m923(vaddq_s32(lo,b.val[0]),vaddq_s32(hi,b.val[1]));
    uint16x8_t packed=vorrq_u16(vorrq_u16(vshlq_n_u16(red,11),vshlq_n_u16(green,6)),
        vorrq_u16(vshlq_n_u16(blue,1),vdupq_n_u16(1)));
    vst1q_u8(out,vrev16q_u8(vreinterpretq_u8_u16(packed)));
}
#else
typedef struct {__m128i lo,hi;} M923Pair;
static M923Pair duplicate4_m923(__m128i a)
{
    return (M923Pair){_mm_unpacklo_epi32(a,a),_mm_unpackhi_epi32(a,a)};
}
static __m128i channel8_m923(__m128i lo,__m128i hi)
{
    __m128i s=_mm_packs_epi32(_mm_srai_epi32(lo,15),_mm_srai_epi32(hi,15));
    return _mm_min_epi16(_mm_max_epi16(s,_mm_setzero_si128()),_mm_set1_epi16(31));
}
static void color_row_m923(const int16_t *luma,__m128i d,
    M923Pair r,M923Pair g,M923Pair b,uint8_t *out)
{
    __m128i y=_mm_loadu_si128((const __m128i_u *)luma),sign=_mm_srai_epi16(y,15);
    __m128i lo=_mm_add_epi32(_mm_slli_epi32(_mm_unpacklo_epi16(y,sign),12),d);
    __m128i hi=_mm_add_epi32(_mm_slli_epi32(_mm_unpackhi_epi16(y,sign),12),d);
    __m128i red=channel8_m923(_mm_add_epi32(lo,r.lo),_mm_add_epi32(hi,r.hi));
    __m128i green=channel8_m923(_mm_add_epi32(lo,g.lo),_mm_add_epi32(hi,g.hi));
    __m128i blue=channel8_m923(_mm_add_epi32(lo,b.lo),_mm_add_epi32(hi,b.hi));
    __m128i packed=_mm_or_si128(_mm_or_si128(_mm_slli_epi16(red,11),_mm_slli_epi16(green,6)),
        _mm_or_si128(_mm_slli_epi16(blue,1),_mm_set1_epi16(1)));
    _mm_storeu_si128((__m128i_u *)out,_mm_or_si128(_mm_slli_epi16(packed,8),_mm_srli_epi16(packed,8)));
}
#endif
static void color(const int16_t planes[384],const uint32_t dither[16],uint8_t *out,size_t stride)
{
    for(unsigned y=0;y<16;y+=2){
        const int16_t *luma_row=planes+(y/8)*128+(y%8)*8;
        const uint32_t *d=dither+(y%4)*4;
#ifdef M923_NEON
        int32x4_t bias=vdupq_n_s32(128*4096);
        int32x4_t d0=vaddq_s32(vreinterpretq_s32_u32(vld1q_u32(d)),bias);
        int32x4_t d1=vaddq_s32(vreinterpretq_s32_u32(vld1q_u32(d+4)),bias);
#else
        __m128i bias=_mm_set1_epi32(128*4096);
        __m128i d0=_mm_add_epi32(_mm_loadu_si128((const __m128i_u *)d),bias);
        __m128i d1=_mm_add_epi32(_mm_loadu_si128((const __m128i_u *)(d+4)),bias);
#endif
        for(unsigned half=0;half<2;half++){
            unsigned uv=y*4+half*4;
            const int16_t *luma=luma_row+half*64;
            uint8_t *pixel=out+y*stride+half*16;
#ifdef M923_NEON
            int16x4_t cb=vld1_s16(planes+256+uv),cr=vld1_s16(planes+320+uv);
            int32x4_t r=vmull_n_s16(cr,5743);
            int32x4_t g=vmlal_n_s16(vmull_n_s16(cb,-1409),cr,-2924);
            int32x4_t b=vmlal_n_s16(vmull_n_s16(cb,7257),cr,-5);
            int32x4x2_t rr=vzipq_s32(r,r),gg=vzipq_s32(g,g),bb=vzipq_s32(b,b);
#else
            __m128i cb=_mm_loadl_epi64((const __m128i_u *)(planes+256+uv));
            __m128i cr=_mm_loadl_epi64((const __m128i_u *)(planes+320+uv));
            __m128i pairs=_mm_unpacklo_epi16(cb,cr);
            M923Pair rr=duplicate4_m923(_mm_madd_epi16(pairs,_mm_set_epi16(5743,0,5743,0,5743,0,5743,0)));
            M923Pair gg=duplicate4_m923(_mm_madd_epi16(pairs,_mm_set_epi16(-2924,-1409,-2924,-1409,-2924,-1409,-2924,-1409)));
            M923Pair bb=duplicate4_m923(_mm_madd_epi16(pairs,_mm_set_epi16(-5,7257,-5,7257,-5,7257,-5,7257)));
#endif
            color_row_m923(luma,d0,rr,gg,bb,pixel);
            color_row_m923(luma+8,d1,rr,gg,bb,pixel+stride);
        }
    }
}
#endif

int t64v_boot_small_color_m598(const int16_t planes[384],
    const uint32_t dither[16], uint8_t out[512])
{
    if (!planes || !dither || !out || !dither_is_valid(dither)) return -1;
#ifdef M923_VECTOR
    /* Preserve the legacy public helper even for overlapping spans.
     * Internal decodes own disjoint plane/table/image buffers. */
    const T64VBoardBuffer r[]={{planes,384*sizeof(*planes)},{dither,16*sizeof(*dither)},{out,512}};
    if(!t64v_board_buffers_disjoint(r,3))color_scalar_m923(planes,dither,out,32);
    else
#endif
    color(planes, dither, out, 32);
    return 0;
}
#ifdef T64V_CODEC_REUSE_M928
#ifdef T64V_TEST_CODEC_REUSE_M928
static uint64_t reuse_counts_m928[3];
void t64v_test_codec_counts_m928(uint64_t out[3])
{memcpy(out,reuse_counts_m928,sizeof reuse_counts_m928);}
#define COUNT_REUSE_M928(i) (++reuse_counts_m928[i])
#else
#define COUNT_REUSE_M928(i) ((void)0)
#endif
static int codec_refresh_m928(T64VRom *rom,T64VCodecM928 *c)
{
    uint8_t bytes[M928_TABLE_BYTES];
    if(t64v_rom_read(rom,0x800422b0U-0x7ffff400U,bytes,sizeof bytes)){
        /* Never substitute cached data for a failed read. A prior
         * complete context may still match a later successful read. */
        COUNT_REUSE_M928(2);return -1;
    }
    if(c->valid&&!memcmp(c->raw,bytes,sizeof bytes)){
        COUNT_REUSE_M928(0);return 0;
    }
    c->valid=0;
    if(codec_parse_m928(bytes,c->dc,c->ac,c->q,c->zig,c->dither)||
       !dither_is_valid(c->dither))return -1;
    for(unsigned i=0;i<64;i++)if(c->zig[i]>=64)return -1;
    memcpy(c->raw,bytes,sizeof bytes);
    c->valid=1;COUNT_REUSE_M928(1);return 0;
}
#undef COUNT_REUSE_M928
T64VCodecM928 *t64v_codec_create_m928(void)
{return calloc(1,sizeof(T64VCodecM928));}
void t64v_codec_destroy_m928(T64VCodecM928 *c){free(c);}
#endif

#ifdef T64V_PROFILE_DECODE_M922
typedef struct {
    T64VDecodeProfileM922 result;
    T64VDecodeClockM922 clock;
    uint64_t start,last;
    int valid;
} DecodeProfileM922;
static void profile_start_m922(DecodeProfileM922 *p)
{
    p->start=p->last=p->clock();
    p->valid=p->last!=UINT64_MAX;
    p->result.stamps=1;
}
static void profile_mark_m922(DecodeProfileM922 *p,unsigned phase)
{
    if(!p->valid)return;
    uint64_t t=p->clock();
    if(t==UINT64_MAX||t<p->last){p->valid=0;return;}
    /* Disjoint, ordered intervals partition [start,t], so accumulated
     * ticks cannot exceed the representable unsigned clock span. */
    p->result.ticks[phase]+=t-p->last;
    p->result.count[phase]++;
    p->result.stamps++;
    p->last=t;
}
static int profile_complete_m922(DecodeProfileM922 *p)
{
    const uint32_t *c=p->result.count;
    if(!p->valid||p->result.stamps!=3904||c[M922_LOAD]!=1||
       c[M922_TABLES]!=1||c[M922_COEFFICIENTS]!=1800||
       c[M922_DC]+c[M922_COLUMN]+c[M922_GENERAL]!=1800||
       c[M922_COLOR]!=300||c[M922_FINISH]!=1)return 0;
    p->result.total=p->last-p->start;
    uint64_t remaining=p->result.total;
    for(unsigned i=0;i<M922_PHASES;i++){
        if(p->result.ticks[i]>remaining)return 0;
        remaining-=p->result.ticks[i];
    }
    return remaining==0;
}
#define M922_PARAMETER ,DecodeProfileM922 *profile
#define M922_NONE ,NULL
#define M922_START() do{if(profile)profile_start_m922(profile);}while(0)
#define M922_MARK(phase) do{if(profile)profile_mark_m922(profile,phase);}while(0)
#else
#define M922_PARAMETER
#define M922_NONE
#define M922_START() ((void)0)
#define M922_MARK(phase) ((void)0)
#endif
#ifdef T64V_CODEC_REUSE_M928
static int small_with_codec_m928(T64VRom *rom,uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592],int game,bool staged,T64VCodecM928 *codec M922_PARAMETER)
#else
static int small(T64VRom *rom, uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592], int game, bool staged M922_PARAMETER)
#endif
{
    if(!rom||!rom->file||!rom->fully_verified||!pixels)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{pixels,T64V_BOOT_IMAGE_BYTES_M592}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
#ifdef T64V_CODEC_REUSE_M928
    const T64VBoardBuffer cr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pixels,T64V_BOOT_IMAGE_BYTES_M592},{codec,sizeof(*codec)}};
    if(!codec||((uintptr_t)codec%_Alignof(T64VCodecM928))||
       !t64v_board_buffers_disjoint(cr,4))return -1;
#endif
    M922_START();
    uint32_t end;
    if (image_limit(rom, handle, game, &end)) return -1;
    /* Original compressed streams have no declared length. Bound
     * to next known handle and at most the configured cap, sufficient for this
     * authenticated revision. No reads beyond the owner ROM. */
    size_t cap=end-handle;if(cap>IMAGE_STREAM_CAP)cap=IMAGE_STREAM_CAP;
#ifdef T64V_PRELOAD_RECOVERY_M936
    const size_t full_cap=end-handle>524288U?524288U:end-handle;
#ifdef T64V_TEST_PRELOAD_RECOVERY_M936
    if(cap>initial_limit_m936)cap=initial_limit_m936;
#endif
#endif
    uint8_t *stream = malloc(cap);
    uint8_t *image = staged ? pixels : malloc(T64V_BOOT_IMAGE_BYTES_M592);
    int rc=T64V_ROM_ERR_MEMORY;
    if(!stream||!image)goto done;
    rc=t64v_rom_read_staged(rom,handle,stream,cap);if(rc)goto done;
    rc=-1;
    if(cap<8||t64v_read_be16(stream)!=320||t64v_read_be16(stream+2)!=240||
       t64v_read_be32(stream+4)!=4)goto done;
    M922_MARK(M922_LOAD);
#ifdef T64V_CODEC_REUSE_M928
    if(codec_refresh_m928(rom,codec))goto done;
    const Prefix *dc=codec->dc,*ac=codec->ac;
    const uint32_t *zig=codec->zig,*dither=codec->dither;
    float (*q)[64]=codec->q;
    float matrix[64];
#else
    Prefix dc[2],ac[2];uint32_t zig[64],dither[16];float q[2][64],matrix[64];
    if (codec_tables(rom, dc, ac, q, zig, dither)) goto done;
    if(!dither_is_valid(dither))goto done;
    for(unsigned i=0;i<64;i++)if(zig[i]>=64)goto done;
#endif
#ifdef M933_PREP
    if(matrix_generate_m933(matrix))goto done;
#else
    T64VOriginalResourceSmallConverterMatrix m={0};
    if(t64v_original_resource_small_converter_matrix_cosine(&m))goto done;
    for(unsigned i=0;i<8;i++)matrix[i]=as_float(0x3eb504f3U);
    for(unsigned i=0;i<56;i++)matrix[i+8]=as_float(m.float_table[i]);
#endif
    int trim_zeros = matrix_is_finite(matrix);
#ifdef M926_VECTOR
    trim_zeros=certify_quantization_m926(trim_zeros,q[0],q[1]);
#endif
    M922_MARK(M922_TABLES);
#ifdef T64V_PRELOAD_RECOVERY_M936
decode_again_m936: ;
#endif
    Bits b={stream,cap,64};int16_t predictors[6]={0},planes[384];float c[64];
    for(unsigned y=0;y<240;y+=16)for(unsigned x=0;x<320;x+=16){
        for(unsigned k=0;k<6;k++){
            unsigned j=k>=4;
            CoefficientShape shape;
#ifdef T64V_PRELOAD_RECOVERY_M936
            int status=coeff(&b,&dc[j],&ac[j],q[j],zig,&predictors[k],c,&shape);
            if(status){
                /* Only an incomplete entropy decision at a shorter bound
                 * may retry. Keep the already resolved resource extent.
                 * Release the short allocation first, reread the full
                 * original bounded stream once, validate header again,
                 * restart all predictors and tiles. Immutable source
                 * and stable FP controls are required. No I/O/alloc/
                 * malformed terminal or transform failure retry.
                 * Profiling retains its single-attempt stamp contract. */
                if(status==M936_EXHAUSTED&&cap<full_cap
#ifdef T64V_PROFILE_DECODE_M922
                    &&!profile
#endif
                ){
                    free(stream);stream=NULL;cap=full_cap;
                    stream=malloc(cap);rc=T64V_ROM_ERR_MEMORY;
                    if(!stream)goto done;
                    rc=t64v_rom_read_staged(rom,handle,stream,cap);
                    if(rc)goto done;
                    rc=-1;
                    if(cap<8||t64v_read_be16(stream)!=320||
                       t64v_read_be16(stream+2)!=240||
                       t64v_read_be32(stream+4)!=4)goto done;
                    goto decode_again_m936;
                }
                goto done;
            }
#else
            if (coeff(&b, &dc[j], &ac[j], q[j], zig, &predictors[k], c, &shape)) goto done;
#endif
            M922_MARK(M922_COEFFICIENTS);
            int16_t *plane = planes + 64*k;
            if (shape.ac_rows == 0 && trim_zeros) {
#ifdef M940_SHORTCUTS
                if(shortcut_dc_m940(c[0],matrix[0],plane,trim_zeros))goto done;
#else
                if (transform_dc(c[0], matrix[0], plane)) goto done;
#endif
                M922_MARK(M922_DC);
            } else if (shape.first_column_only && trim_zeros) {
#ifdef M940_SHORTCUTS
                if(shortcut_column_m940(matrix,c,shape.ac_rows,plane,trim_zeros))goto done;
#else
                if (transform_column(matrix, c, shape.ac_rows, plane)) goto done;
#endif
                M922_MARK(M922_COLUMN);
            } else {
                unsigned rows = trim_zeros ? shape.ac_rows : 8;
                if (transform(matrix, c, plane, trim_zeros, rows)) goto done;
                M922_MARK(M922_GENERAL);
            }
        }
        color(planes, dither, image + 2*(y*320 + x), 2*320);
        M922_MARK(M922_COLOR);
    }
    if (!staged) memcpy(pixels, image, T64V_BOOT_IMAGE_BYTES_M592);
    rc = 0;
done:
    free(stream);
    if (!staged) free(image);
    if(!rc)M922_MARK(M922_FINISH);
    return rc;
}

#ifdef T64V_CODEC_REUSE_M928
/* Legacy APIs still prepare their own fresh tables per call, and retain
 * their staged/nonstaged and title/game distinctions. */
static int small(T64VRom *rom,uint32_t handle,uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592],
    int game,bool staged M922_PARAMETER)
{
    T64VCodecM928 c;
    c.valid=0;
    return small_with_codec_m928(rom,handle,pixels,game,staged,&c
#ifdef T64V_PROFILE_DECODE_M922
        ,profile
#endif
    );
}
int t64v_rom_decode_prepared_m928(T64VCodecM928 *c,T64VRom *rom,uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592])
{
    return small_with_codec_m928(rom,handle,pixels,1,true,c M922_NONE);
}
#endif

int t64v_rom_boot_small_m598(T64VRom *rom,uint32_t handle,uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592])
{
    return small(rom,handle,pixels,0,false M922_NONE);
}
int t64v_rom_game_image_m608(T64VRom *rom,uint32_t handle,uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592])
{
    return small(rom,handle,pixels,1,false M922_NONE);
}

int t64v_rom_decode_staged_game_image_m863(T64VRom *rom, uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592])
{
    return small(rom, handle, pixels, 1, true M922_NONE);
}

#ifdef T64V_PROFILE_DECODE_M922
int t64v_rom_decode_profile_m922(T64VRom *rom,uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592],T64VDecodeClockM922 clock,T64VDecodeProfileM922 *out)
{
    if(!rom||!pixels||!clock||!out||((uintptr_t)out%_Alignof(T64VDecodeProfileM922)))return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {pixels,T64V_BOOT_IMAGE_BYTES_M592},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    DecodeProfileM922 p={.clock=clock};
    int rc=small(rom,handle,pixels,1,true,&p);
    if(!rc&&profile_complete_m922(&p))*out=p.result;
    return rc;
}
#endif
#undef M922_PARAMETER
#undef M922_NONE
#undef M922_START
#undef M922_MARK

#ifdef T64V_INCREMENTAL_IMAGE_M896
/* Offline prototype. Keep the accepted synchronous decoder intact.
 * The fixed row-major tile order, six predictors and bit cursor survive
 * across calls. All file reads happen in begin; step cannot touch ROM.
 * A later caller must account for begin's own unbounded I/O latency. */
struct T64VImageJobM896 {
    uint32_t handle;
    uint8_t *stream;
    size_t capacity;
    Bits bits;
    Prefix dc[2], ac[2];
    uint32_t zig[64], dither[16];
    float q[2][64], matrix[64];
    int16_t predictors[6];
    unsigned progress;
    int trim_zeros, failed;
    uint8_t image[T64V_BOOT_IMAGE_BYTES_M592];
};

void t64v_image_job_destroy_m896(T64VImageJobM896 *job)
{
    if (!job) return;
    free(job->stream);
    free(job);
}

int t64v_image_job_begin_m896(T64VRom *rom, uint32_t handle, T64VImageJobM896 **out)
{
    if (!rom || !rom->file || !rom->fully_verified || !out) return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {out,sizeof(*out)}};
    if (!t64v_board_buffers_disjoint(r,3) || *out) return -1;
    uint32_t end;
    if (image_limit(rom,handle,1,&end)) return -1;
    size_t cap=end-handle;
    if (cap>IMAGE_STREAM_CAP) cap=IMAGE_STREAM_CAP;
    T64VImageJobM896 *job=calloc(1,sizeof(*job));
    if (!job) return T64V_ROM_ERR_MEMORY;
    job->capacity=cap;
    job->stream=malloc(cap);
    int rc=T64V_ROM_ERR_MEMORY;
    if (!job->stream) goto fail;
    rc=t64v_rom_read_staged(rom,handle,job->stream,cap);
    if (rc) goto fail;
    rc=-1;
    if (cap<8 || t64v_read_be16(job->stream)!=320 ||
        t64v_read_be16(job->stream+2)!=240 || t64v_read_be32(job->stream+4)!=4)
        goto fail;
    if (codec_tables(rom,job->dc,job->ac,job->q,job->zig,job->dither)) goto fail;
    if (!dither_is_valid(job->dither)) goto fail;
    for (unsigned i=0;i<64;i++) if(job->zig[i]>=64) goto fail;
#ifdef M933_PREP
    if(matrix_generate_m933(job->matrix))goto fail;
#else
    T64VOriginalResourceSmallConverterMatrix m={0};
    if (t64v_original_resource_small_converter_matrix_cosine(&m)) goto fail;
    for (unsigned i=0;i<8;i++) job->matrix[i]=as_float(0x3eb504f3U);
    for (unsigned i=0;i<56;i++) job->matrix[i+8]=as_float(m.float_table[i]);
#endif
    job->trim_zeros=matrix_is_finite(job->matrix);
#ifdef M926_VECTOR
    job->trim_zeros=certify_quantization_m926(job->trim_zeros,job->q[0],job->q[1]);
#endif
    job->bits=(Bits){job->stream,cap,64};
    job->handle=handle;
    *out=job;
    return 0;
fail:
    t64v_image_job_destroy_m896(job);
    return rc;
}

int t64v_image_job_step_m896(T64VImageJobM896 *job, unsigned budget)
{
    if (!job || !budget || budget>300 || job->failed) return -1;
#ifdef M926_VECTOR
    /* A resumable caller may change its FP controls between steps.
     * The numeric certificate survives, the FP environment does not. */
    int step_trim=job->trim_zeros;
    if(step_trim>=2&&!transform_environment_m926())step_trim=1;
#endif
    while (budget-- && job->progress<300) {
        int16_t planes[384]; float c[64];
        for (unsigned k=0;k<6;k++) {
            unsigned j=k>=4;
            CoefficientShape shape;
            if (coeff(&job->bits,&job->dc[j],&job->ac[j],job->q[j],
                job->zig,&job->predictors[k],c,&shape)) goto fail;
            int16_t *plane=planes+64*k;
            int rc;
            if (shape.ac_rows==0 && job->trim_zeros)
#ifdef M940_SHORTCUTS
                rc=shortcut_dc_m940(c[0],job->matrix[0],plane,step_trim);
#else
                rc=transform_dc(c[0],job->matrix[0],plane);
#endif
            else if (shape.first_column_only && job->trim_zeros)
#ifdef M940_SHORTCUTS
                rc=shortcut_column_m940(job->matrix,c,shape.ac_rows,plane,step_trim);
#else
                rc=transform_column(job->matrix,c,shape.ac_rows,plane);
#endif
            else
#ifdef M926_VECTOR
                rc=transform(job->matrix,c,plane,step_trim,
                    step_trim?shape.ac_rows:8);
#else
                rc=transform(job->matrix,c,plane,job->trim_zeros,
                    job->trim_zeros?shape.ac_rows:8);
#endif
            if (rc) goto fail;
        }
        unsigned y=16*(job->progress/20), x=16*(job->progress%20);
        color(planes,job->dither,job->image+2*(y*320+x),640);
        job->progress++;
    }
    return job->progress==300;
fail:
    job->failed=1;
    return -1;
}

unsigned t64v_image_job_progress_m896(const T64VImageJobM896 *job)
{
    return job?job->progress:0;
}

int t64v_image_job_copy_m896(const T64VImageJobM896 *job, uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592])
{
    if (!job || !pixels || job->failed || job->progress!=300 || job->handle!=handle)
        return -1;
    const T64VBoardBuffer r[]={{job,sizeof(*job)},{job->stream,job->capacity},
        {pixels,T64V_BOOT_IMAGE_BYTES_M592}};
    if (!t64v_board_buffers_disjoint(r,3)) return -1;
    memcpy(pixels,job->image,T64V_BOOT_IMAGE_BYTES_M592);
    return 0;
}

#ifdef T64V_SPLIT_START_M901
/* Separate loader deliberately never exposes a partially initialized
 * M896 job. Normal synchronous and M900 experimental paths are unchanged. */
struct T64VImageLoadM901 {
    T64VImageJobM896 *job;
    uintptr_t reader_address,file_address;
    uint64_t generation;
    size_t loaded;
    unsigned swap_mask;
    int phase;
};

static int split_source_valid(const T64VRom *rom)
{
    return rom && rom->file && rom->fully_verified && rom->length==T64V_ROM_SIZE &&
        (rom->swap_mask==0 || rom->swap_mask==1 || rom->swap_mask==3);
}

void t64v_image_load_destroy_m901(T64VImageLoadM901 *loader)
{
    if(!loader)return;
    t64v_image_job_destroy_m896(loader->job);
    free(loader);
}

int t64v_image_load_begin_m901(T64VRom *rom,uint64_t generation,uint32_t handle,
    T64VImageLoadM901 **out)
{
    if(!split_source_valid(rom)||!generation||!out)return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3)||*out)return T64V_ROM_ERR_PARAM;
    uint32_t end;
    if(image_limit(rom,handle,1,&end))return T64V_ROM_ERR_REVISION;
    size_t cap=end-handle;
    if(cap>IMAGE_STREAM_CAP)cap=IMAGE_STREAM_CAP;
    if(cap<8)return T64V_ROM_ERR_REVISION;
    T64VImageLoadM901 *loader=calloc(1,sizeof(*loader));
    if(!loader)return T64V_ROM_ERR_MEMORY;
    T64VImageJobM896 *job=calloc(1,sizeof(*job));
    if(!job){free(loader);return T64V_ROM_ERR_MEMORY;}
    loader->job=job;
    job->stream=malloc(cap);
    if(!job->stream){t64v_image_load_destroy_m901(loader);return T64V_ROM_ERR_MEMORY;}
    job->capacity=cap;job->handle=handle;
    loader->reader_address=(uintptr_t)rom;loader->file_address=(uintptr_t)rom->file;
    loader->generation=generation;loader->swap_mask=rom->swap_mask;
    loader->phase=T64V_LOAD_STREAM_M901;
    *out=loader;
    return 0;
}

int t64v_image_load_phase_m901(const T64VImageLoadM901 *loader)
{
    return loader&&loader->job?loader->phase:T64V_LOAD_FAILED_M901;
}

int t64v_image_load_advance_m901(T64VImageLoadM901 *loader,T64VRom *rom,uint64_t generation)
{
    if(!loader||!loader->job||loader->phase==T64V_LOAD_FAILED_M901)
        return T64V_ROM_ERR_PARAM;
    T64VImageJobM896 *job=loader->job;
    if(!split_source_valid(rom)||loader->reader_address!=(uintptr_t)rom||
       loader->file_address!=(uintptr_t)rom->file||loader->generation!=generation||
       loader->swap_mask!=rom->swap_mask){
        loader->phase=T64V_LOAD_FAILED_M901;
        return T64V_ROM_ERR_REVISION;
    }
    int rc=T64V_ROM_ERR_REVISION;
    if(loader->phase==T64V_LOAD_READY_M901)return 1;
    if(loader->phase==T64V_LOAD_STREAM_M901){
        size_t n=job->capacity-loader->loaded;
        if(n>4096U)n=4096U;
        rc=t64v_rom_read_staged(rom,job->handle+(uint32_t)loader->loaded,
            job->stream+loader->loaded,n);
        if(rc)goto fail;
        if(!loader->loaded&&(t64v_read_be16(job->stream)!=320||
           t64v_read_be16(job->stream+2)!=240||t64v_read_be32(job->stream+4)!=4)){
            rc=T64V_ROM_ERR_REVISION;goto fail;
        }
        loader->loaded+=n;
        if(loader->loaded==job->capacity)loader->phase=T64V_LOAD_TABLES_M901;
        return 0;
    }
    if(loader->phase!=T64V_LOAD_TABLES_M901)goto fail;
    if(codec_tables(rom,job->dc,job->ac,job->q,job->zig,job->dither))goto fail;
    if(!dither_is_valid(job->dither))goto fail;
    for(unsigned i=0;i<64;i++)if(job->zig[i]>=64)goto fail;
#ifdef M933_PREP
    if(matrix_generate_m933(job->matrix))goto fail;
#else
    T64VOriginalResourceSmallConverterMatrix m={0};
    if(t64v_original_resource_small_converter_matrix_cosine(&m))goto fail;
    for(unsigned i=0;i<8;i++)job->matrix[i]=as_float(0x3eb504f3U);
    for(unsigned i=0;i<56;i++)job->matrix[i+8]=as_float(m.float_table[i]);
#endif
    job->trim_zeros=matrix_is_finite(job->matrix);
#ifdef M926_VECTOR
    job->trim_zeros=certify_quantization_m926(job->trim_zeros,job->q[0],job->q[1]);
#endif
    job->bits=(Bits){job->stream,job->capacity,64};
    loader->phase=T64V_LOAD_READY_M901;
    return 1;
fail:
    loader->phase=T64V_LOAD_FAILED_M901;
    return rc;
}

int t64v_image_load_take_m901(T64VImageLoadM901 *loader,T64VImageJobM896 **out)
{
    if(!loader||!loader->job||loader->phase!=T64V_LOAD_READY_M901||!out)
        return T64V_ROM_ERR_PARAM;
    T64VImageJobM896 *job=loader->job;
    const T64VBoardBuffer r[]={{loader,sizeof(*loader)},{job,sizeof(*job)},
        {job->stream,job->capacity},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||*out)return T64V_ROM_ERR_PARAM;
    *out=job;loader->job=NULL;
    loader->phase=T64V_LOAD_FAILED_M901; /* consumed: no second transfer */
    return 0;
}
#endif
#endif
