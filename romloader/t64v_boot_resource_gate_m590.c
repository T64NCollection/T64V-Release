#include "t64v_boot_resource_gate_m590.h"
int t64v_boot_resource_ack_m590(T64VBootWorkerM580 *w)
{
    if(!w||w->output_pending!=1U||!w->globals.resource)return -1;
    /* Original caller 12960 clears handle before leaf JR delay
     * clears the pending flag. No scene fields are touched. */
    w->globals.resource=0;
    w->output_pending=0;
    return 0;
}
int t64v_boot_resource_advance_m590(T64VBootResourceGateM590 *g,
    T64VBootResourceFreeM590 release,void *ctx)
{
    if(!g||!release||!g->busy||g->counter>=64U)return -1;
    T64VBootResourceGateM590 n=*g;
    ++n.counter;
    if(n.counter==64U){
        if(!n.scratch||(n.scratch&3U)||release(ctx,0x80270800U,n.scratch))return -1;
        n.previous=n.busy=n.scratch=0;
    }
    *g=n;return 0;
}
