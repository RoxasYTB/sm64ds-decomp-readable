#ifndef NITRO_GX_G3IMM_LIGHT_H
#define NITRO_GX_G3IMM_LIGHT_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/hw/io_registers.h"

typedef enum {
    GX_LIGHTID_0 = 0,
    GX_LIGHTID_1 = 1,
    GX_LIGHTID_2 = 2,
    GX_LIGHTID_3 = 3
} GXLightId;

#define GX_RGB(r, g, b) ((u16)(((r) << 0) | ((g) << 5) | ((b) << 10)))

#define GX_PACK_LIGHTVECTOR_PARAM(light_id, x, y, z) \
    ((u32)(((((x) >> 3) & 0x3ff) << 0) |            \
           ((((y) >> 3) & 0x3ff) << 10) |           \
           ((((z) >> 3) & 0x3ff) << 20) |           \
           ((light_id) << 30)))
#define GX_PACK_LIGHTCOLOR_PARAM(light_id, rgb) ((u32)(((light_id) << 30) | (rgb)))

static inline void G3_LightVector(GXLightId light_id, fx16 x, fx16 y, fx16 z)
{
    REG_LIGHT_VECTOR = GX_PACK_LIGHTVECTOR_PARAM(light_id, x, y, z);
}

static inline void G3_LightColor(GXLightId light_id, u16 rgb)
{
    REG_LIGHT_COLOR = GX_PACK_LIGHTCOLOR_PARAM(light_id, rgb);
}

#endif
