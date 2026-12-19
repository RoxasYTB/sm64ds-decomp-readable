#ifndef OV080_MAT_H
#define OV080_MAT_H

#include "base_types.h"

struct MontyMoleMatrix {
    u32 texAddr;
    u32 pltAddr;
    u32 dif_amb;
    u32 spe_emi;
    u32 param;
};

#endif
