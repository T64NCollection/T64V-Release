#include "rotation_kick.h"

int32_t t64v_find_rotation_kick(const T64VRotationKickSettings *settings,
                                int32_t candidate_selector,
                                T64VRotationKickPredicate check,
                                void *context,
                                int32_t *chosen_offset) {
    /* Original instruction flow: test zero first, then +/-1 when
     * board+0x2C9 nonzero; doubled-size shape enables +/-2 kicks.
     * Only the first accepted candidate updates a2 output.
     */
    const int32_t candidates[5]={0,-1,1,-2,2};
    const int count=(settings->allow_kicks!=0U
                     ? (settings->doubled_size!=0 ? 5:3) : 1);
    int i;
    for(i=0;i<count;i++) {
        if(check(context,candidate_selector,candidates[i],0)!=0) {
            *chosen_offset=candidates[i];
            return 1;
        }
    }
    return 0;
}
