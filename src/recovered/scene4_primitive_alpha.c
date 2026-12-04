#include "scene4_primitive_alpha.h"

uint8_t t64v_scene4_primitive_alpha(uint16_t scene_halfword)
{
    return scene_halfword == 0 ? UINT8_MAX : (uint8_t)scene_halfword;
}
