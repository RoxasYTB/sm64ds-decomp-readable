#ifndef NITRO_GX_G2_OAM_H
#define NITRO_GX_G2_OAM_H

#include "nitro/gx/gx_shared.h"

typedef enum {
    GX_OAM_MODE_NORMAL = 0,
    GX_OAM_MODE_XLU = 1,
    GX_OAM_MODE_OBJWND = 2,
    GX_OAM_MODE_BITMAPOBJ = 3
} GXOamMode;

#define GX_OAM_ATTR01_MODE_SHIFT 10
#define GX_OAM_ATTR01_MODE_MASK 0x00000c00
#define GX_OAM_ATTR2_CPARAM_SHIFT 12
#define GX_OAM_ATTR2_CPARAM_MASK 0xf000

static inline void G2_SetOBJMode(GXOamAttr *oam, GXOamMode mode, int cParam) {
    oam->attr01 = (oam->attr01 & ~GX_OAM_ATTR01_MODE_MASK) | (mode << GX_OAM_ATTR01_MODE_SHIFT);
    oam->attr2 =
        (u16)((oam->attr2 & ~GX_OAM_ATTR2_CPARAM_MASK) | (cParam << GX_OAM_ATTR2_CPARAM_SHIFT));
}

#endif
