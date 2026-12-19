#ifndef NITRO_FX_FX_TRIG_H
#define NITRO_FX_FX_TRIG_H

#include "nitro/fx/fx_types.h"

extern const fx16 FX_SinCosTable_[];

#ifdef __cplusplus
extern "C" {
#endif

extern const fx16 FX_AtanTable_[128];
unsigned short FX_Atan2(fx32, fx32);

#ifdef __cplusplus
}
#endif

static inline fx16 FX_SinIdx(int idx)
{
    return FX_SinCosTable_[idx * 2];
}

static inline fx16 FX_CosIdx(int idx)
{
    return FX_SinCosTable_[idx * 2 + 1];
}

#endif
