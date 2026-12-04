#include "controller_inactive_reset.h"

int t64v_original_controller_descriptor_clear(uint8_t desc[44]) {
    if(!desc)return -1;
    /* Original SB at0x8000DF60, SW at0xDF64,
     * final SB at0xDF6C executes in JR delay.
     * Byte+36,+37 and all other bytes unchanged.
     */
    desc[38]=0U;
    desc[32]=0U;
    desc[33]=0U;
    desc[34]=0U;
    desc[35]=0U;
    desc[39]=0U;
    return 0;
}

int t64v_original_all_controller_descriptors_clear(
    uint8_t desc176[176],uint32_t *counter) {
    unsigned i;
    if(!desc176 || !counter)return -1;
    *counter=0U; /* Original source SW 0x8000DF8C */
    for(i=0U;i<4U;i++) {
        /* Original nested JAL 0x8000DF60:
         * source a0=s0 in JAL delay slot0xDF9C,
         * increment s0 by44 and compare to 0x8004E520.
         */
        (void)t64v_original_controller_descriptor_clear(
            desc176+i*T64V_ORIGINAL_CONTROLLER_DESC_BYTES);
    }
    return 0;
}
