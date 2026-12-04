#include "scene4_original_common_tail.h"
#include <stddef.h>
/* MIPS SRA by 16 on signed 32-bit, then AND 0x7fff. This bit expression
 * preserves the exact low 15 bits without implementation-defined C shifts. */
static uint16_t half15(uint32_t v){return (uint16_t)((v>>16)&UINT32_C(0x7fff));}
static int16_t bits16(uint32_t v)
{
    uint32_t low=v&UINT32_C(0xffff);
    return (int16_t)(low<UINT32_C(0x8000)?
        (int32_t)low:(int32_t)low-INT32_C(65536));
}
int t64v_original_scene4_common_tail_postlookup(T64VScene4CommonTail *s,
    uint32_t lookup20,uint32_t lookup24,uint32_t flags)
{
    T64VScene4CommonTail n;
    uint16_t a,b,c,d;
    if(s==NULL)return -1;
    n=*s;
    a=half15(lookup24);b=(uint16_t)(lookup24&UINT32_C(0x7fff));
    c=half15(lookup20);d=(uint16_t)(lookup20&UINT32_C(0x7fff));
    n.f0=1;
    n.f2=bits16((uint32_t)a-1U);
    n.f4=bits16((uint32_t)b-1U);
    n.f6=bits16((uint32_t)c+2U);
    n.f8=bits16((uint32_t)d+2U);
    n.f10=bits16((uint32_t)a-15U);
    n.f12=bits16((uint32_t)b-1U);
    n.f22=1;
    n.f23=(uint8_t)(flags&3U);
    n.f24=1;
    *s=n;
    return 0;
}
