#include "scene_resource_cosine_normal.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <limits.h>
static float as_float(uint32_t x)
{
    float f;
    memcpy(&f,&x,sizeof(f));
    return f;
}
static uint32_t as_bits(float x)
{
    uint32_t w;
    memcpy(&w,&x,sizeof(w));
    return w;
}
static double as_double(uint64_t x)
{
    double d;
    memcpy(&d,&x,sizeof(d));
    return d;
}
int t64v_original_resource_cosine_normal(uint32_t f12_bits,
    uint32_t *f0_bits)
{
    volatile double t10,t14,t6,t0,t4,t8,t2,t16;
    volatile float f0,absx;
    int32_t quotient;
    uint32_t exponent9=(f12_bits>>22U)&UINT32_C(511);
    const volatile double inv_pi=as_double(UINT64_C(0x3fd45f306dc9c883));
    const volatile double pi_hi=as_double(UINT64_C(0x400921fb50000000));
    const volatile double pi_low=as_double(UINT64_C(0x3e6110b4611a6263));
    const volatile double c4=as_double(UINT64_C(0x3ec5dbdf0e314bfe));
    const volatile double c3=as_double(UINT64_C(0xbf29f6ffeea56814));
    const volatile double c2=as_double(UINT64_C(0x3f8110ed3804c2a0));
    const volatile double c1=as_double(UINT64_C(0xbfc55554bc83656d));
    const volatile double half=0.5;
    float x;
    if(f0_bits==NULL || exponent9>=310U)return -1;
    x=as_float(f12_bits);
    if(!(x>=-64.0f && x<=64.0f))return -1;
    /* Source C.LT.S zero,input then BC1FL with NEG.S in its
     * taken delay slot; the helper is cosine-like (even in x). */
    absx=x>0.0f?x:-x;
    t10=(double)absx*inv_pi;
    t14=t10+half;
    if(0.0<=t14) {
        t6=t14+half;
        quotient=(int32_t)t6;  /* source TRUNC.W.D */
    } else {
        t10=t14-half;
        quotient=(int32_t)t10;
    }
    t0=(double)quotient-half;
    t4=t0*pi_hi;
    t8=t0*pi_low;
    t2=(double)absx-t4;
    t2=t2-t8;
    t14=t2*t2;
    t4=c4*t14;
    t8=t4+c3;
    t10=t8*t14;
    t6=t10+c2;
    t8=t6*t14;
    t16=c1+t8;
    if((quotient&1)==0) {
        t4=t2*t14;
        t6=t4*t16;
        t10=t6+t2;
        f0=(float)t10;
    } else {
        t8=t2*t14;
        t4=t8*t16;
        t6=t4+t2;
        f0=(float)t6;
        f0=-f0;
    }
    *f0_bits=as_bits(f0);
    return 0;
}
