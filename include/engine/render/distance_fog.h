#ifndef FOG_H
#define FOG_H
#include "base_types.h"

struct Fog {
    u8  mDensity[0x20];
    u8  mEnabled;
    u8  mShift;
    u16 mOffset;
    u16 mColor;
    u8  pad_026[0x2];
#ifdef __cplusplus
    void Init(unsigned short, fx32, fx32);
#endif
};

typedef char Fog_size_must_be_0x28[sizeof(struct Fog) == 0x28 ? 1 : -1];
typedef struct Fog Fog;

#endif
