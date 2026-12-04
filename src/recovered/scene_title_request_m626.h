#ifndef T64V_SCENE_TITLE_REQUEST_M626_H
#define T64V_SCENE_TITLE_REQUEST_M626_H
#include <stdint.h>
#include <stddef.h>
typedef struct {uint32_t visible,table,alpha,mask,index;} T64VTitleRequestM626;
/* Original phase3 foreground branch 8002359C..800235C8. */
int t64v_title_request_m626(const uint8_t *,size_t,T64VTitleRequestM626 *);
#endif
