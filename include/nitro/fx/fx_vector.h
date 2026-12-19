#ifndef NITRO_FX_FX_VEC_H
#define NITRO_FX_FX_VEC_H

#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void VEC_Add(const VecFx32 *, const VecFx32 *, VecFx32 *);
void VEC_Subtract(const VecFx32 *, const VecFx32 *, VecFx32 *);

fx32 VEC_DotProduct(const VecFx32 *, const VecFx32 *);
void VEC_CrossProduct(const VecFx32 *, const VecFx32 *, VecFx32 *);

fx32 VEC_Mag(const VecFx32 *);
fx32 VEC_Fx16Mag(const VecFx16 *);

void VEC_Normalize(const VecFx32 *, VecFx32 *);
void VEC_Fx16Normalize(const VecFx16 *, VecFx16 *);

void VEC_MultAdd(fx32, const VecFx32 *, const VecFx32 *, VecFx32 *);

fx32 VEC_Distance(const VecFx32 *, const VecFx32 *);

#ifdef __cplusplus
}
#endif

#endif
