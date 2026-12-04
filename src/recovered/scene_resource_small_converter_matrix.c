#include "scene_resource_small_converter_matrix.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
static float source_float(uint32_t u)
{
    float f;
    memcpy(&f,&u,4U);
    return f;
}
static uint32_t source_word(float f)
{
    uint32_t u;
    memcpy(&u,&f,4U);
    return u;
}
int t64v_original_resource_small_converter_matrix(
    T64VOriginalResourceSmallConverterMatrix *state)
{
    T64VOriginalResourceSmallConverterMatrix next;
    uint32_t row,col,at;
    /* 0x8004AF84 is the original ROM source single-precision
     * constant loaded at 0x800101C0. No original media bytes here. */
    const volatile float pi_over_16=source_float(UINT32_C(0x3e490fdb));
    const volatile float one=1.0f, half=0.5f;
    if(state==NULL)return -1;
    for(at=0U;at<56U;at++) {
        uint32_t raw=state->helper_results[at];
        if((raw&UINT32_C(0x7f800000))==UINT32_C(0x7f800000))
            return -1;
    }
    next=*state;
    for(row=0U;row<7U;row++) {
        const volatile float frow=(float)(row+1U);
        for(col=0U;col<8U;col++) {
            /* Source 101FC..10218 N64: CVT.S.W col; ADD.S twice;
             * ADD.S 1.0; MUL.S frow; MUL.S PI/16, in that order.
             * Preserve f32 rounding after every original operation.
             * Source JAL 0x80027E60 takes f12. */
            const volatile float a=(float)col;
            const volatile float twice=a+a;
            const volatile float plus_one=twice+one;
            const volatile float product=plus_one*frow;
            const volatile float angle=product*pi_over_16;
            const volatile float helper=source_float(
                next.helper_results[row*8U+col]);
            const volatile float scaled=helper*half;
            at=row*8U+col;
            next.helper_arguments[at]=source_word(angle);
            next.float_table[at]=source_word(scaled);
        }
    }
    *state=next;
    return 0;
}
