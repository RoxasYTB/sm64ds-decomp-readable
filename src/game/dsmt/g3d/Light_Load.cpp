#include "types.h"
#include "Ov007Light.h"
#include "nitro/gx/g3imm_light.h"
#include "dsmt/g3d.h"

void Light_Load(Ov007Light *light) {
    if (light->enabled == 0)
        return;
    G3_LightVector(light->id, light->dirX, light->dirY, light->dirZ);
    G3_LightColor(light->id, light->color);
}
