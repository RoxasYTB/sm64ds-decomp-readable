#ifndef MTX43_H
#define MTX43_H

#include "nitro/fx/fx_types.h"

typedef union Mtx43 {
    int a[12];
    VecFx32 r[4];
} Mtx43;

#endif
