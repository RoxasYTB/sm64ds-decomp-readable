#ifndef PRIVATE_GX_STATE_H
#define PRIVATE_GX_STATE_H

#include "base_types.h"

typedef struct GXVRamCnt {
    u16 lcdc;
    u16 bg;
    u16 obj;
    u16 arm7;
    u16 tex;
    u16 texPltt;
    u16 clrImg;
    u16 bg_ext_pltt;
    u16 objExtPltt;
    u16 sub_bg;
    u16 sub_obj;
    u16 sub_bgExtPltt;
    u16 sub_objExtPltt;
} GXVRamCnt;

typedef char GXVRamCntSizeMustBe0x1a[sizeof(GXVRamCnt) == 0x1a ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
extern GXVRamCnt g_gx_state;
#ifdef __cplusplus
}
#endif

#endif
