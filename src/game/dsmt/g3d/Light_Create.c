#include "types.h"
#include "Ov007Light.h"
#include "Ov007MenuMem.h"

extern VecFx32 gLightDefaultSource;
extern void Light_UpdateDirection(Ov007Light *light);

/* Builds hardware light `id`: white, enabled, shining from
 * gLightDefaultSource towards the origin. */
Ov007Light *Light_Create(int id) {
    Ov007Light *light = MenuMem_Alloc(0, sizeof(Ov007Light));
    light->id = id;
    light->source = gLightDefaultSource;
    {
        VecFx32 zero = {0, 0, 0};
        light->target = zero;
    }
    light->color = GX_RGB(31, 31, 31);
    light->enabled = 1;
    Light_UpdateDirection(light);
    return light;
}
