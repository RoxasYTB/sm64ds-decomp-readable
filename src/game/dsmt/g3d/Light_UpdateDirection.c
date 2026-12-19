#include "Ov007Light.h"
#include "Ov007Fixed.h"
#include "nitro/fx/fx_vec.h"

/* Rederives the light's direction from its two points. */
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
