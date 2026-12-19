#ifndef MTX43_H
#define MTX43_H

#include "nitro/fx/fx_types.h"

typedef union MtxFx43Raw {
    int a[12];
    VecFx32 r[4];
} MtxFx43Raw;

#endif
