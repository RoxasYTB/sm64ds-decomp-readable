#ifndef OV007_LIGHT_H
#define OV007_LIGHT_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_immediate_light.h"

typedef struct MenuLight {
    GXLightId id;

    VecFx32 target;
    VecFx32 source;

    s16 dir_x;
    s16 dir_y;
    s16 dir_z;
    u16 color;
    int enabled;
} MenuLight;

typedef char Ov007LightSizeMustBe0x28[sizeof(MenuLight) == 0x28 ? 1 : -1];

#endif
