#include "scene4_original_phase_handoff.h"
#include <stddef.h>
#include <stdint.h>
int t64v_original_scene4_phase_request(
    T64VOriginalScene4PhaseHandoff *state,
    T64VOriginalScene4PhaseNotify notify,void *context,int *changed)
{
    T64VOriginalScene4PhaseHandoff n,prior;
    if(state==NULL || changed==NULL)return -1;
    /* The result flag must not overwrite any of the source state fields.
     * Test the actual accessed ranges using subtraction rather than
     * adding pointer ends (which could wrap uintptr_t). */
    {
        uintptr_t a=(uintptr_t)state,b=(uintptr_t)changed;
        if((a<=b && b-a<sizeof(*state)) ||
           (b<a && a-b<sizeof(*changed)))return -1;
    }
    if(state->active_field20==state->requested_field24) {
        *changed=0;
        return 0;
    }
    if(notify==NULL)return -1;
    prior=*state;
    n=prior;
    n.previous_request_field26=n.active_field20;
    n.queued_field22=n.requested_field24;
    /* The original source stages +26 and +22 BEFORE the notifier runs
     * (the latter SH is in JAL's delay slot). Expose those exact fields
     * to the callback too, restoring on a synthetic callback failure.
     * The external callback must not itself mutate the state struct;
     * unrelated callback effects remain its own responsibility. */
    *state=n;
    if(notify(context,UINT32_C(15))!=0) {
        *state=prior;
        return -1;
    }
    *changed=1;
    return 0;
}
int t64v_original_scene4_phase_latch(
    T64VOriginalScene4PhaseHandoff *state)
{
    T64VOriginalScene4PhaseHandoff n;
    if(state==NULL)return -1;
    n=*state;
    n.previous_field18=n.active_field20;
    n.active_field20=n.queued_field22;
    n.submode_field68=n.submode_field70;
    if(n.active_field20!=5 && n.active_field20!=7 &&
       n.active_field20!=9) {
        n.submode_field68=0;
        n.submode_field70=0;
    }
    *state=n;
    return 0;
}
