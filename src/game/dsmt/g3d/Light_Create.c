#include "types.h"
#include "Ov007Light.h"
#include "Ov007MenuMem.h"
#include "dsmt/g3d.h"

Ov007Light *Light_Create(GXLightId id) {
    Ov007Light *light = (Ov007Light *)MenuMem_Alloc(0, sizeof(Ov007Light));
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
