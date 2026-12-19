#ifndef OV007_LIGHT_H
#define OV007_LIGHT_H

#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/gx/g3imm_light.h"

typedef struct Ov007Light {
    GXLightId id;

    VecFx32 target;
    VecFx32 source;

    s16 dirX;
    s16 dirY;
    s16 dirZ;
    u16 color;
    int enabled;
} Ov007Light;

typedef char Ov007Light_size_must_be_0x28[sizeof(Ov007Light) == 0x28 ? 1 : -1];

#endif
