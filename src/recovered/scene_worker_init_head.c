#include "scene_worker_init_head.h"
#include "scene_data_word_encode.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
int t64v_original_scene_worker_init_head(T64VOriginalSceneInitHead *state,
    T64VOriginalInitHook hook,void *context)
{
    T64VOriginalSceneInitHead staged;
    uint32_t decoded[90]={0U};
    if(state==NULL || hook==NULL)return -1;
    staged=*state;
    /* Source 0x8001CD18..0x8001CD24: JAL original memset(360,0),
     * then explicit SH0 to five scene transition/status halfwords.
     * All five are ALREADY zero because whole original scene is reset. */
    memset(staged.live,0,sizeof staged.live);
    /* Source 0x8001CD54: JAL actual original encoder 0x8000CEC0,
     * with a0=0x800DE8B8,a1=0x800DEA20,a2=360 in JAL delay slot. */
    if(t64v_scene_data_word_encode(staged.encoded_scene,decoded,
           360U,90U)!=0)return -1;
    /* Three source external init routines may modify staged scene;
     * the INITIAL encoded scene was produced BEFORE these callbacks. */
    if(hook(context,T64V_ORIGINAL_INIT_CONTEXT_A,&staged,0U,0U)!=0 ||
       hook(context,T64V_ORIGINAL_INIT_CONTEXT_B,&staged,0U,0U)!=0 ||
       hook(context,T64V_ORIGINAL_INIT_CONTEXT_C,&staged,0U,0U)!=0)
        return -1;
    /* Source 0x8001CD94..0x8001CDCC source topology:
     * global_owner=0x800DEBA8; global_root=0x800DEBB0;
     * owner[0]=0; root[1]=0; owner[1]=root; root[0]=owner. */
    staged.owner_global=UINT32_C(0x800DEBA8);
    staged.root_global=UINT32_C(0x800DEBB0);
    staged.owner_word0=0U;
    staged.root_next=0U;
    staged.owner_next=UINT32_C(0x800DEBB0);
    staged.root_word0=UINT32_C(0x800DEBA8);
    /* Source original JAL 0x80004FE8 starts first allocation;
     * original SW root[0]=owner is its JAL delay slot, so allocator
     * sees the FULL initialized topology. */
    if(hook(context,T64V_ORIGINAL_INIT_ALLOCATOR,&staged,
             UINT32_C(0x80270800),5632U)!=0)return -1;
    *state=staged;
    return 0;
}
