#include "menu/gfx3d/menu_light.h"
#include "menu/util/fixed_point.h"
#include "nitro/fx/fx_vector.h"
#include "menu/gfx3d/gfx3d.h"

void light_update_direction(Ov007Light* light)
{
    VecFx32 v;
    VEC_Subtract(&light->target, &light->source, &v);
    VEC_Normalize(&v, &v);
    light->dir_x = v.x;
    light->dir_y = v.y;
    light->dir_z = v.z;
    if (light->dir_x > NORMAL_COMPONENT_MAX)
        light->dir_x = NORMAL_COMPONENT_MAX;
    if (light->dir_y > NORMAL_COMPONENT_MAX)
        light->dir_y = NORMAL_COMPONENT_MAX;
    if (light->dir_z > NORMAL_COMPONENT_MAX)
        light->dir_z = NORMAL_COMPONENT_MAX;
}
