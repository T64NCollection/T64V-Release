#ifndef T64V_VITA_BOOT_IMAGE_M597_H
#define T64V_VITA_BOOT_IMAGE_M597_H
#include "../platform/t64v_boot_service_m596.h"
#include <vita2d.h>
/* Developer GPU adapter for the source-selected background buffer.
 * It does not reproduce N64 RDP combiner/VI or title glyph overlays.
 * Caller owns graphics init, frame lifecycle and service state. */
typedef struct {
    vita2d_texture *texture;
    unsigned visible;
} T64VVitaBootImageM597;
int t64v_vita_boot_image_init_m597(T64VVitaBootImageM597 *);
int t64v_vita_boot_image_prepare_m597(T64VVitaBootImageM597 *,const T64VBootServiceM596 *);
int t64v_vita_boot_image_draw_m597(const T64VVitaBootImageM597 *);
void t64v_vita_boot_image_close_m597(T64VVitaBootImageM597 *);
#endif
