#ifndef NITRO_FX_FX_CP_H
#define NITRO_FX_FX_CP_H

#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

fx32 FX_Div(fx32, fx32);
fx32 FX_Inv(fx32);
fx32 FX_Sqrt(fx32);
fx32 FX_InvSqrt(fx32);
fx64c FX_DivFx64c(fx32, fx32);
fx64c FX_GetDivResultFx64c(void);
fx32 FX_GetDivResult(void);
void FX_InvAsync(fx32);
void FX_DivAsync(fx32, fx32);
fx32 FX_GetSqrtResult(void);
void FX_SqrtAsync(fx32);
int FX_DivS32(int, int);
int FX_ModS32(int, int);

#ifdef __cplusplus
}
#endif

#endif
