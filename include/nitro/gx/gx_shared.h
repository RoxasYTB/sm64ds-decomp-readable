#ifndef NITRO_GX_GXCOMMON_H
#define NITRO_GX_GXCOMMON_H

#include "base_types.h"

typedef union GXOamAttr {
    u32 attr01;
    struct {
        u16 attr0;
        u16 attr1;
        u16 attr2;
        u16 attr3;
    };
    struct {
        u32 y : 8;
        u32 rsMode : 2;
        u32 objMode : 2;
        u32 mosaic : 1;
        u32 color_mode : 1;
        u32 shape : 2;
        u32 x : 9;
        u32 rsParam : 5;
        u32 size : 2;
        u32 char_no : 10;
        u32 priority : 2;
        u32 c_param : 4;
        u32 _3 : 16;
    };
} GXOamAttr;

#endif
