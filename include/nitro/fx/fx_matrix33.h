#ifndef NITRO_FX_FX_MTX33_H
#define NITRO_FX_FX_MTX33_H

#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void MTX_MultVec33(const VecFx32 *, const MtxFx33 *, VecFx32 *);

#ifdef __cplusplus
}
#endif

struct Matrix3x3;

#ifdef __cplusplus
extern "C" {
#endif

void MTX_Identity44_(void *m);
void MTX_Identity33_(struct Matrix3x3 *m);
void MTX_RotX33_(struct Matrix3x3 *m, s32 s, s32 c);
void MTX_RotY33_(struct Matrix3x3 *m, int s, int c);
void MTX_RotZ33_(struct Matrix3x3 *m, int s, int c);

#ifdef __cplusplus
}
#endif

#endif
