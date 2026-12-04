#ifndef T64V_SCENE_SETTINGS_RENDER_M574_H
#define T64V_SCENE_SETTINGS_RENDER_M574_H
#include "scene_setup_render_request_m570.h"
/* Original stage2 label and value calls, before the decorative GBI tail.
 * Values identify ROM table slots, not copied strings. */
typedef struct {
    uint32_t table,selected,value;
} T64VSettingsValueM574;
typedef struct {
    uint32_t label_count;
    T64VSetupRenderListM570 labels[4];
    uint32_t count;
    T64VSettingsValueM574 values[3];
} T64VSettingsRenderM574;
int t64v_original_settings_render_m574(const uint8_t *,size_t,T64VSettingsRenderM574 *);
#endif
