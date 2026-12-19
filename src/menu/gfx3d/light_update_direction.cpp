#include "menu/gfx3d/menu_light.h"
#include "menu/util/fixed_point.h"
#include "nitro/fx/fx_vector.h"
#include "menu/gfx3d/gfx3d.h"

void Light_UpdateDirection(Ov007Light *light) {
    VecFx32 v;
    VEC_Subtract(&light->target, &light->source, &v);
    VEC_Normalize(&v, &v);
    light->dirX = v.x;
    light->dirY = v.y;
    light->dirZ = v.z;
    if (light->dirX > NORMAL_COMPONENT_MAX)
        light->dirX = NORMAL_COMPONENT_MAX;
    if (light->dirY > NORMAL_COMPONENT_MAX)
        light->dirY = NORMAL_COMPONENT_MAX;
    if (light->dirZ > NORMAL_COMPONENT_MAX)
        light->dirZ = NORMAL_COMPONENT_MAX;
}
