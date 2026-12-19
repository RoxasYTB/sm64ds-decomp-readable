#ifndef OV007_LIGHT_H
#define OV007_LIGHT_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_immediate_light.h"

typedef struct Ov007Light {
    GXLightId id;

    VecFx32 target;
    VecFx32 source;

    s16 dir_x;
    s16 dir_y;
    s16 dir_z;
    u16 color;
    int enabled;
} Ov007Light;

typedef char Ov007LightSizeMustBe0x28[sizeof(Ov007Light) == 0x28 ? 1 : -1];

#endif
