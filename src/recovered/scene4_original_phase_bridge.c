#include "scene4_original_phase_bridge.h"
#include <stddef.h>
int t64v_original_scene4_phase_bridge(T64VOriginalScene4PhaseBridge *s)
{
 T64VOriginalScene4PhaseBridge n;
 if(s==NULL)return -1;
 n=*s;
 if(n.source_field20==6)n.destination_field24=5;
 else if(n.source_field20==8)n.destination_field24=7;
 else if(n.source_field20==10)n.destination_field24=9;
 else return 0;
 n.field28=0;
 n.field30=0;
 *s=n;
 return 0;
}
