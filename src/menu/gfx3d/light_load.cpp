#include "base_types.h"
#include "menu/gfx3d/menu_light.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "menu/gfx3d/gfx3d.h"

void light_load(Ov007Light *light) {
    if (light->enabled == 0)
        return;
    G3_LightVector(light->id, light->dir_x, light->dir_y, light->dir_z);
    G3_LightColor(light->id, light->color);
}
