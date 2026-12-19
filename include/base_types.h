#ifndef TYPES_H
#define TYPES_H

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned long long u64;
typedef signed long long s64;

typedef unsigned long size_t;

typedef signed int intptr_t;

#ifndef FIXED_POINT_SCALARS_DEFINED
#define FIXED_POINT_SCALARS_DEFINED
typedef signed int fx32;
typedef signed long long fx64;
typedef signed long long fx64c;
typedef signed short fx16;
#endif

#include "engine/math/unit_scales.h"

#ifdef __cplusplus
#include "nitro/fx/fx_types.h"
typedef struct FxVec3 : VecFx32 {
#else
typedef struct FxVec3 {
    fx32 x, y, z;
#endif
#ifdef __cplusplus

    FxVec3(const FxVec3& o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
    }

#ifdef VECTOR3_DECLARE_STRUCTORS
    ~FxVec3();
    FxVec3();
    FxVec3(fx32, fx32, fx32);
#else
    ~FxVec3()
    { }

    FxVec3()
    { }
    FxVec3(fx32 x_, fx32 y_, fx32 z_)
    {
        x = x_;
        y = y_;
        z = z_;
    }
#endif
#endif
} FxVec3;

#ifdef VECTOR3_DECLARE_STRUCTORS
#include "game/player/player_trail.h"
inline FxVec3::FxVec3()
{ }
inline FxVec3::~FxVec3()
{ }
inline FxVec3::FxVec3(fx32 x_, fx32 y_, fx32 z_)
{
    x = x_;
    y = y_;
    z = z_;
}
#endif

#ifdef __cplusplus

typedef char Vector3SizeMustBe0xc[sizeof(FxVec3) == 0xc ? 1 : -1];
#endif

typedef struct ShortVec3 {
    s16 x, y, z;
#ifdef __cplusplus

    ~ShortVec3()
    { }

    inline ShortVec3();
#endif
} ShortVec3;

#ifdef __cplusplus
typedef char Vector3SSizeMustBe0x6[sizeof(ShortVec3) == 6 ? 1 : -1];
#endif

typedef float f32;
typedef double f64;

typedef volatile unsigned char vu8;
typedef volatile signed char vs8;
typedef volatile unsigned short vu16;
typedef volatile signed short vs16;
typedef volatile unsigned int vu32;
typedef volatile signed int vs32;

typedef int YoshiEatResult;

#ifndef __cplusplus
typedef int bool;
#endif

#endif
