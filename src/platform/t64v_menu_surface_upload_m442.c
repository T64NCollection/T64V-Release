#include "t64v_menu_surface_upload_m442.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#if defined(T64V_ALIGNED_UPLOAD_M916) && !defined(T64V_BULK_UPLOAD_M914)
#error "M916 requires the M914 bulk copy implementation"
#endif
#ifdef T64V_BULK_UPLOAD_M914
#if defined(__ARM_NEON) && defined(__BYTE_ORDER__) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
#include <arm_neon.h>
#define T64V_BULK_VECTOR_M914 1
#elif defined(__SSE2__) && defined(__BYTE_ORDER__) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
#include <emmintrin.h>
#define T64V_BULK_VECTOR_M914 1
#endif
#ifdef T64V_TEST_BULK_UPLOAD_M914
static unsigned bulk_copies_m914,fallback_copies_m914;
void t64v_test_upload_counts_m914(unsigned out[2])
{
    out[0]=bulk_copies_m914;out[1]=fallback_copies_m914;
}
#define COUNT_BULK_M914() (++bulk_copies_m914)
#define COUNT_FALLBACK_M914() (++fallback_copies_m914)
#else
#define COUNT_BULK_M914() ((void)0)
#define COUNT_FALLBACK_M914() ((void)0)
#endif
#ifdef T64V_BULK_VECTOR_M914
/* Only after M442 validated full disjoint bounds. 307200 is a
 * multiple of 64. Destination is 16-byte aligned, source only
 * needs its ordinary uint32_t alignment. CPU-owned source remains
 * live and unchanged throughout the synchronous transfer.
 * No streaming/non-temporal stores, DMA, new memory mapping or
 * GPU synchronization changes. The caller still owns the GPU wait. */
static void bulk_copy_m914(uint8_t *dst,const uint8_t *src)
{
    const size_t bytes=T64V_M442_SOURCE_W*T64V_M442_SOURCE_H*4U;
    _Static_assert(T64V_M442_SOURCE_W*T64V_M442_SOURCE_H*4U%64U==0,
        "M914 fixed surface is composed of complete 64-byte groups");
    for(size_t i=0;i<bytes;i+=64U){
#if defined(__ARM_NEON)
        uint8x16x4_t group=vld1q_u8_x4(src+i);
        vst1q_u8_x4(dst+i,group);
#else
        __m128i a=_mm_loadu_si128((const __m128i_u *)(src+i));
        __m128i b=_mm_loadu_si128((const __m128i_u *)(src+i+16U));
        __m128i c=_mm_loadu_si128((const __m128i_u *)(src+i+32U));
        __m128i d=_mm_loadu_si128((const __m128i_u *)(src+i+48U));
        _mm_store_si128((__m128i *)(dst+i),a);
        _mm_store_si128((__m128i *)(dst+i+16U),b);
        _mm_store_si128((__m128i *)(dst+i+32U),c);
        _mm_store_si128((__m128i *)(dst+i+48U),d);
#endif
    }
}
#endif
#endif

static int disjoint(const void *a,size_t n,const void *b,size_t m)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    if(x>UINTPTR_MAX-n||y>UINTPTR_MAX-m)return 0;
    return x+n<=y||y+m<=x;
}
#ifdef T64V_UPLOAD_MEASURE_M917
#ifndef T64V_ALIGNED_UPLOAD_M916
#error "M917 requires M916 alignment"
#endif
int t64v_menu_surface_upload_measured_m917(
#else
int t64v_menu_surface_upload_m442(
#endif
    void *dst,size_t dst_bytes,size_t dst_stride,
    const uint32_t *src,size_t src_pixels,
    size_t src_stride,unsigned width,unsigned height
#ifdef T64V_UPLOAD_MEASURE_M917
    ,unsigned requested,uint32_t *actual
#endif
    )
{
    unsigned y;
    uint8_t *target=(uint8_t*)dst;
    const uint8_t *original=(const uint8_t*)src;
    size_t src_bytes,row_bytes;
    const uint16_t endian=1U;
    if(!dst||!src||width!=T64V_M442_SOURCE_W||
       height!=T64V_M442_SOURCE_H||
       *(const uint8_t*)&endian!=1U||
       src_pixels>SIZE_MAX/sizeof(uint32_t)||
       src_stride<width||src_stride>src_pixels/height)
        return -1;
    row_bytes=(size_t)width*4U;
    if(dst_stride<row_bytes||
       (size_t)(height-1U)>SIZE_MAX/dst_stride||
       (size_t)(height-1U)*dst_stride>SIZE_MAX-row_bytes||
       dst_bytes<(size_t)(height-1U)*dst_stride+row_bytes)
        return -1;
    src_bytes=src_pixels*sizeof(uint32_t);
    if(!disjoint(dst,dst_bytes,src,src_bytes))return -1;
#ifdef T64V_UPLOAD_MEASURE_M917
    if(requested>1||!actual||((uintptr_t)actual&3U)||
       !disjoint(actual,sizeof(*actual),src,src_bytes)||!disjoint(actual,sizeof(*actual),dst,dst_bytes))return -1;
#endif
#ifdef T64V_BULK_UPLOAD_M914
#ifdef T64V_BULK_VECTOR_M914
    if(
#ifdef T64V_UPLOAD_MEASURE_M917
       requested&&
#endif
       dst_stride==row_bytes&&src_stride==width&&
#ifdef T64V_ALIGNED_UPLOAD_M916
       !(((uintptr_t)target|(uintptr_t)original)&63U)){
#else
       !((uintptr_t)target&15U)&&!((uintptr_t)original&3U)){
#endif
        bulk_copy_m914(target,original);
        COUNT_BULK_M914();
#ifdef T64V_UPLOAD_MEASURE_M917
        *actual=1;
#endif
        return 0;
    }
#endif
    COUNT_FALLBACK_M914();
#endif
#ifdef T64V_UPLOAD_MEASURE_M917
    *actual=0;
#endif
    if (dst_stride == row_bytes && src_stride == width) {
        memcpy(target, original, row_bytes * height);
        return 0;
    }
    for(y=0U;y<height;y++)
        memcpy(target+(size_t)y*dst_stride,
               original+(size_t)y*src_stride*4U,row_bytes);
    return 0;
}

#ifdef T64V_UPLOAD_MEASURE_M917
/* Unmeasured presentations retain the original copy path, with the
 * same aligned CPU storage. Both measured routes share validation. */
int t64v_menu_surface_upload_m442(void *dst,size_t bytes,size_t stride,
    const uint32_t *src,size_t pixels,size_t src_stride,unsigned width,unsigned height)
{
    uint32_t route;
    return t64v_menu_surface_upload_measured_m917(dst,bytes,stride,src,pixels,src_stride,width,height,0,&route);
}
#endif
