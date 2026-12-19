#ifndef OV080_MAT_H
#define OV080_MAT_H

#include "base_types.h"

struct Ov080Mat {
    u32 texAddr;
    u32 pltAddr;
    u32 difAmb;
    u32 speEmi;
    u32 param;
};

#endif
