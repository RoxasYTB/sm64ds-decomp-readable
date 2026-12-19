#ifndef NITRO_FX_FX_MTX33_H
#define NITRO_FX_FX_MTX33_H

#include "nitro/fx/fx.h"

#ifdef __cplusplus
extern "C" {
#endif

void MTX_MultVec33(const VecFx32 *, const MtxFx33 *, VecFx32 *);

#ifdef __cplusplus
}
#endif

#endif
