#ifndef NITRO_GX_G3_UTIL_H
#define NITRO_GX_G3_UTIL_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

union Matrix4x3;

#ifdef __cplusplus
extern "C" {
#endif
void G3i_PerspectiveW_(fx32, fx32, fx32, fx32, fx32, fx32, int, union Matrix4x3 *);
void G3i_LookAt_(const VecFx32 *, const VecFx32 *, const VecFx32 *, int, MtxFx43 *);

void G3_LoadTexMtxEnv(int *);
#ifdef __cplusplus
}

inline void G3i_LookAt_(const VecFx32 *camPos, const VecFx32 *camUp, const VecFx32 *target,
                        int bPosMode, Matrix4x3 *mtx) {
    G3i_LookAt_(camPos, camUp, target, bPosMode, (MtxFx43 *)mtx);
}
#endif

#endif
