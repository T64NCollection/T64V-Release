#ifndef T64V_SCENE_SETUP_RENDER_REQUEST_M570_H
#define T64V_SCENE_SETUP_RENDER_REQUEST_M570_H
#include <stddef.h>
#include <stdint.h>
/* Exact source call arguments for 80024084..80024364, excluding the
 * display-list cursor. All table values are original ROM locators.
 * Supported: setup stage0 and stage1 single player; NOT join/settings/
 * ready or full original graphics. No ROM bytes embedded. */
typedef struct {
    uint32_t table,alpha;
    int32_t mask,index;
} T64VSetupRenderListM570;
typedef struct {
    uint32_t count;
    T64VSetupRenderListM570 lists[3];
} T64VSetupRenderRequestM570;
int t64v_original_setup_render_request_m570(const uint8_t *,size_t,T64VSetupRenderRequestM570 *);
#endif
