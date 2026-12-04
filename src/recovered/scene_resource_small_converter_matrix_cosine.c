#include "scene_resource_small_converter_matrix_cosine.h"
#include "scene_resource_cosine_normal.h"
#include "scene_resource_small_converter_matrix.h"
#include <stddef.h>
#include <stdint.h>
int t64v_original_resource_small_converter_matrix_cosine(
    T64VOriginalResourceSmallConverterMatrix *state)
{
    T64VOriginalResourceSmallConverterMatrix staged;
    uint32_t i;
    if(state==NULL)return -1;
    staged=*state;
    /* M358 source equivalent computes actual 56 f12 angle words.
     * Initial controlled f0 words here are irrelevant and never
     * published; use finite zero for this first angle-only pass. */
    for(i=0U;i<56U;i++)staged.helper_results[i]=0U;
    if(t64v_original_resource_small_converter_matrix(&staged)!=0)
        return -1;
    for(i=0U;i<56U;i++) {
        uint32_t result;
        if(t64v_original_resource_cosine_normal(
            staged.helper_arguments[i],&result)!=0)return -1;
        staged.helper_results[i]=result;
    }
    /* Repeat M358 exact source 7x8 multiplication and table write,
     * but NOW with actual recovered M360 cosine-helper f0 words. */
    if(t64v_original_resource_small_converter_matrix(&staged)!=0)
        return -1;
    *state=staged;
    return 0;
}
