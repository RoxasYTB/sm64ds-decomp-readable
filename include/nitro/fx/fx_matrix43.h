#ifndef NITRO_FX_FX_MTX43_H
#define NITRO_FX_FX_MTX43_H

#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void MTX_MultVec43(const VecFx32 *, const MtxFx43 *, VecFx32 *);

int MTX_Inverse43(const MtxFx43 *, MtxFx43 *);

#ifdef __cplusplus
}
#endif

#endif
