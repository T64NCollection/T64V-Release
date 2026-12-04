/* T64V: independent port of the verified TNTV ROM I/O pattern.
 * Source: owner's TNTV v1.0 project; crypto by Brad Conte (public domain).
 * No N64 program/asset bytes or reverse-engineered data stored here.
 */
#include "t64v_rom_reader.h"
#include "third_party/crypto-algorithms/sha256.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#ifdef T64V_STARTUP_TIMING
#include <psp2/kernel/processmgr.h>
#endif

#if defined(T64V_ROM_NORMALIZE_M929) && !defined(T64V_PORTABLE_NORMALIZE_M929)
#if defined(__ARM_NEON)
#include <arm_neon.h>
#define M929_NEON 1
#elif defined(__SSE2__)
#include <emmintrin.h>
#define M929_SSE2 1
#endif
#endif
#ifdef T64V_ROM_NORMALIZE_M929
/* Complete four-byte words only, either disjoint buffers or the exact
 * same buffer. Swap operations are endian independent. Byte loads/stores
 * accept arbitrary addresses; memcpy keeps the scalar word path free of
 * alignment and effective-type assumptions. */
static void normalize_words_m929(uint8_t *dst,const uint8_t *src,size_t n,unsigned mask)
{
    size_t i=0;
#ifdef M929_NEON
    if(mask==1){
        for(;n-i>=16;i+=16)vst1q_u8(dst+i,vrev16q_u8(vld1q_u8(src+i)));
    }else{
        for(;n-i>=16;i+=16)vst1q_u8(dst+i,vrev32q_u8(vld1q_u8(src+i)));
    }
#elif defined(M929_SSE2)
    for(;n-i>=16;i+=16){
        __m128i v=_mm_loadu_si128((const __m128i_u *)(src+i));
        v=_mm_or_si128(_mm_slli_epi16(v,8),_mm_srli_epi16(v,8));
        if(mask==3)v=_mm_or_si128(_mm_slli_epi32(v,16),_mm_srli_epi32(v,16));
        _mm_storeu_si128((__m128i_u *)(dst+i),v);
    }
#endif
    for(;i<n;i+=4){
        uint32_t v;memcpy(&v,src+i,4);
        v=((v&UINT32_C(0x00ff00ff))<<8)|((v&UINT32_C(0xff00ff00))>>8);
        if(mask==3)v=(v<<16)|(v>>16);
        memcpy(dst+i,&v,4);
    }
}
/* A read chunk contains whole original words, including the surrounding
 * bytes for an unaligned request. Preserve the old scalar mapping at
 * the leading/trailing partial words, never read beyond the chunk. */
static void normalize_span_m929(uint8_t *dst,const uint8_t *raw,size_t prefix,size_t n,unsigned mask)
{
    size_t i=0;
    while(i<n&&((prefix+i)&3U)){
        dst[i]=raw[(prefix+i)^mask];i++;
    }
    size_t whole=(n-i)&~(size_t)3U;
    normalize_words_m929(dst+i,raw+prefix+i,whole,mask);
    i+=whole;
    for(;i<n;i++)dst[i]=raw[(prefix+i)^mask];
}
#endif

static const uint8_t s_expected_sha256[32]={
    0xba,0x63,0x05,0xef,0xc6,0xa8,0xd8,0xae,
    0x1e,0xa4,0xb4,0x8e,0x71,0x4d,0x8e,0x56,
    0xab,0xfd,0xa8,0x72,0xd8,0x2a,0xf1,0xe2,
    0xba,0x4d,0x77,0x01,0xb1,0x16,0x6d,0x2e
};
void t64v_rom_close(T64VRom *r) {
    if(!r) return;
    free(r->cache);
    if(r->file) fclose(r->file);
    memset(r,0,sizeof(*r));
}
static int read_bytes(T64VRom *r, void *out, size_t len) {
    r->disk_reads++;
    return fread(out,1,len,r->file)==len ? T64V_ROM_OK : T64V_ROM_ERR_IO;
}

static int rom_read(T64VRom *r, uint32_t off, void *out, size_t len, bool staged) {
    uint8_t *dst=out;
    size_t done=0;
    if(!r || !r->file || (!out && len)) return T64V_ROM_ERR_PARAM;
    if(off>r->length || len>r->length-off) return T64V_ROM_ERR_BOUND;
    if(!len) return T64V_ROM_OK;
    /* An exact owner-ROM SHA256 check MUST precede installing cache.
     * Unsigned subtraction avoids accidental overflow on range ends.
     * A partial cache-overlap falls back to normal file reads.
     */
    if(r->cache &&
       off>=r->cache_start &&
       (uint64_t)(off-r->cache_start)+(uint64_t)len<=r->cache_size) {
        memcpy(dst,r->cache+(off-r->cache_start),len);
        r->cache_hits++;
        return T64V_ROM_OK;
    }
    if(staged && !r->swap_mask) {
        if(fseek(r->file,(long)off,SEEK_SET)!=0) return T64V_ROM_ERR_IO;
        return read_bytes(r,dst,len);
    }
    while(done<len) {
        uint8_t raw[4100];
        uint32_t here=off+(uint32_t)done, align=here & ~3U;
        size_t prefix=(size_t)(here-align), n=len-done, k;
        size_t readlen;
        if(n>4096U) n=4096U;
        readlen=(prefix+n+3U)&~(size_t)3U;
        if((uint64_t)align+readlen>r->length) return T64V_ROM_ERR_BOUND;
        /* Aligned chunks are contiguous. Unaligned chunks overlap by one
         * word to cover byte-order conversion at both ends. */
        if((!done || prefix) && fseek(r->file,(long)align,SEEK_SET)!=0)
            return T64V_ROM_ERR_IO;
        if(read_bytes(r,raw,readlen)!=T64V_ROM_OK)
            return T64V_ROM_ERR_IO;
        if(!r->swap_mask) memcpy(dst+done,raw+prefix,n);
#ifdef T64V_ROM_NORMALIZE_M929
        else if(r->swap_mask==1||r->swap_mask==3)
            normalize_span_m929(dst+done,raw,prefix,n,r->swap_mask);
#endif
        else for(k=0;k<n;k++) dst[done+k]=raw[(prefix+k)^r->swap_mask];
        done+=n;
    }
    return T64V_ROM_OK;
}
int t64v_rom_read(T64VRom *r, uint32_t off, void *out, size_t len) {
    return rom_read(r,off,out,len,false);
}
int t64v_rom_read_staged(T64VRom *r, uint32_t off, void *out, size_t len) {
    return rom_read(r,off,out,len,true);
}
int t64v_rom_cache_range(T64VRom *r,uint32_t offset,size_t length) {
    uint8_t *buffer;
    int rc;
    if(!r || !r->file || !r->fully_verified)
        return T64V_ROM_ERR_REVISION;
    if(length==0 || length>65536U ||
       (uint64_t)offset+(uint64_t)length>r->length)
        return T64V_ROM_ERR_BOUND;
    if(r->cache) {
        if(r->cache_start==offset && r->cache_size==length)
            return T64V_ROM_OK;
        return T64V_ROM_ERR_PARAM;
    }
    buffer=(uint8_t*)malloc(length);
    if(!buffer)return T64V_ROM_ERR_MEMORY;
    /* The source read function handles all original owner ROM
     * byte orders and only installs the cache after full success.
     * A failed fill releases temporary memory and keeps the
     * original unmodified on-disk read path available.
     */
    rc=t64v_rom_read(r,offset,buffer,length);
    if(rc!=T64V_ROM_OK) {
        free(buffer);
        return rc;
    }
    r->cache_start=offset;
    r->cache_size=(uint32_t)length;
    r->cache=buffer;
    return T64V_ROM_OK;
}
static int verify_full(T64VRom *r, T64VRomVerifyProgress progress, void *context)
{
    SHA256_CTX ctx;
    uint8_t digest[32], *buffer;
    uint32_t done=0;
    int rc=T64V_ROM_ERR_IO;
    if(!r || !r->file || r->length!=T64V_ROM_SIZE) return T64V_ROM_ERR_PARAM;
    if(r->fully_verified) return T64V_ROM_OK;
    /* Keep the verification buffer on the heap. */
#ifdef T64V_ROM_VERIFY_LARGE_READ
    size_t read_bytes = T64V_ROM_VERIFY_LARGE_READ_BYTES;
    buffer = malloc(read_bytes);
    if (!buffer) {
        read_bytes = T64V_ROM_VERIFY_READ_BYTES;
        buffer = malloc(read_bytes);
    }
#else
    const size_t read_bytes = T64V_ROM_VERIFY_READ_BYTES;
    buffer = malloc(read_bytes);
#endif
    if(!buffer) return T64V_ROM_ERR_MEMORY;
    sha256_init(&ctx);
#ifdef T64V_STARTUP_TIMING
    T64VRomVerifyTiming timing = {.valid = 1};
#ifdef T64V_ROM_VERIFY_LARGE_READ
    timing.read_bytes = (uint32_t)read_bytes;
#endif
#endif
    if(fseek(r->file,0,SEEK_SET)!=0) goto cleanup;
    if(progress) progress(context,0);
    while(done<T64V_ROM_SIZE) {
        size_t n=T64V_ROM_SIZE-done;
#ifndef T64V_ROM_NORMALIZE_M929
        size_t i;
#endif
        if(n>read_bytes) n=read_bytes;
#ifdef T64V_STARTUP_TIMING
        const uint64_t read_begin = sceKernelGetProcessTimeWide();
#endif
        if(fread(buffer,1,n,r->file)!=n) goto cleanup;
#ifdef T64V_STARTUP_TIMING
        const uint64_t read_end = sceKernelGetProcessTimeWide();
#endif
#ifdef T64V_ROM_NORMALIZE_M929
        if(r->swap_mask)normalize_words_m929(buffer,buffer,n,r->swap_mask==1?1U:3U);
#else
        if(r->swap_mask) for(i=0;i<n;i+=4) {
            uint8_t a=buffer[i],b=buffer[i+1],c=buffer[i+2],d=buffer[i+3];
            if(r->swap_mask==1) {
                buffer[i]=b;buffer[i+1]=a;buffer[i+2]=d;buffer[i+3]=c;
            } else {
                buffer[i]=d;buffer[i+1]=c;buffer[i+2]=b;buffer[i+3]=a;
            }
        }
#endif
#ifdef T64V_STARTUP_TIMING
        const uint64_t normalized = r->swap_mask ? sceKernelGetProcessTimeWide() : read_end;
#endif
        sha256_update(&ctx,buffer,n);
#ifdef T64V_STARTUP_TIMING
        const uint64_t hashed = sceKernelGetProcessTimeWide();
        if (read_begin <= read_end && read_end <= normalized && normalized <= hashed) {
            timing.read_us += read_end - read_begin;
            timing.normalize_us += normalized - read_end;
            timing.hash_us += hashed - normalized;
        } else {
            timing.valid = 0;
        }
#endif
        done+=(uint32_t)n;
        if(progress) progress(context,done);
    }
#ifdef T64V_STARTUP_TIMING
    const uint64_t final_begin = sceKernelGetProcessTimeWide();
#endif
    sha256_final(&ctx,digest);
#ifdef T64V_STARTUP_TIMING
    const uint64_t final_end = sceKernelGetProcessTimeWide();
    if (final_end >= final_begin)
        timing.hash_us += final_end - final_begin;
    else
        timing.valid = 0;
#endif
    rc=(memcmp(digest,s_expected_sha256,sizeof(digest))==0)?
       T64V_ROM_OK:T64V_ROM_ERR_REVISION;
    if(rc==T64V_ROM_OK) {
        r->fully_verified=1;
#ifdef T64V_STARTUP_TIMING
        r->verification_timing = timing;
#endif
    }
cleanup:
    free(buffer);
    return rc;
}
int t64v_rom_verify_full(T64VRom *r)
{
    return verify_full(r,NULL,NULL);
}
int t64v_rom_open(T64VRom *r, const char *path)
{
    return t64v_rom_open_with_progress(r,path,NULL,NULL);
}
int t64v_rom_open_with_progress(T64VRom *r, const char *path,
    T64VRomVerifyProgress progress, void *context)
{
    uint8_t head[4];
    long n;
    int rc=T64V_ROM_ERR_IO;
    if(!r || !path) return T64V_ROM_ERR_PARAM;
    memset(r,0,sizeof(*r));
    r->file=fopen(path,"rb");
    if(!r->file) return T64V_ROM_ERR_OPEN;
    if(fseek(r->file,0,SEEK_END)!=0) goto fail;
    n=ftell(r->file);
    if(n<0) goto fail;
    if(n!=(long)T64V_ROM_SIZE) { rc=T64V_ROM_ERR_SIZE; goto fail; }
    r->length=T64V_ROM_SIZE;
    if(fseek(r->file,0,SEEK_SET)!=0 || fread(head,1,4,r->file)!=4) goto fail;
    if(!memcmp(head,"\x80\x37\x12\x40",4)) r->swap_mask=0;
    else if(!memcmp(head,"\x37\x80\x40\x12",4)) r->swap_mask=1;
    else if(!memcmp(head,"\x40\x12\x37\x80",4)) r->swap_mask=3;
    else { rc=T64V_ROM_ERR_FORMAT; goto fail; }
    rc=verify_full(r,progress,context);
    if(rc==T64V_ROM_OK) return T64V_ROM_OK;
fail:
    t64v_rom_close(r);
    return rc;
}
const char *t64v_rom_error(int code) {
    switch(code) {
        case T64V_ROM_OK: return "ROM verified";
        case T64V_ROM_ERR_PARAM: return "Invalid ROM loader arguments";
        case T64V_ROM_ERR_OPEN: return "ROM not found or unreadable";
        case T64V_ROM_ERR_SIZE: return "ROM size is not 8 MiB";
        case T64V_ROM_ERR_FORMAT: return "Not a supported .z64/.v64/.n64 image";
        case T64V_ROM_ERR_REVISION: return "Unsupported Tetris 64 ROM content/revision";
        case T64V_ROM_ERR_IO: return "ROM read failed";
        case T64V_ROM_ERR_BOUND: return "ROM request is out of bounds";
        case T64V_ROM_ERR_MEMORY: return "Not enough memory";
        default: return "Unknown ROM loader failure";
    }
}
