#include "score_global_status_notify_m409.h"
int t64v_original_score_global_status_notify_m409(
    int16_t original_signed_count,
    uint8_t *original_records, size_t original_records_bytes)
{
    int i;
    if(original_signed_count<=0)return 0;
    /* At worst int16 max=32767, multiplication by eight fits
     * size_t even on 32-bit Vita. Original MIPS did no bounds
     * checks; preflight before mutating any caller-supplied state.
     */
    if(original_records==0 ||
       original_records_bytes<(size_t)original_signed_count*8U)
        return -1;
    for(i=0;i<(int)original_signed_count;i++) {
        uint8_t *status=original_records+(size_t)i*8U+6U;
        if(*status!=0U && *status!=4U && *status!=6U)
            *status=6U;
    }
    return (int)original_signed_count;
}
