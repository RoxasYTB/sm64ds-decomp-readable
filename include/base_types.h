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

#ifndef NITRO_FX_SCALAR_TYPES
#define NITRO_FX_SCALAR_TYPES
typedef signed int fx32;
typedef signed long long fx64;
typedef signed long long fx64c;
typedef signed short fx16;
#endif

#include "engine/math/unit_scales.h"

#ifdef __cplusplus
#include "nitro/fx/fx_types.h"
typedef struct Vector3 : VecFx32 {
#else
typedef struct Vector3 {
    fx32 x, y, z;
#endif
#ifdef __cplusplus

    Vector3(const Vector3& o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
    }

#ifdef VECTOR3_DECLARE_STRUCTORS
    ~Vector3();
    Vector3();
    Vector3(fx32, fx32, fx32);
#else
    ~Vector3()
    { }

    Vector3()
    { }
    Vector3(fx32 x_, fx32 y_, fx32 z_)
    {
        x = x_;
        y = y_;
        z = z_;
    }
#endif
#endif
} Vector3;

#ifdef VECTOR3_DECLARE_STRUCTORS
#include "game/player/player_trail.h"
inline Vector3::Vector3()
{ }
inline Vector3::~Vector3()
{ }
inline Vector3::Vector3(fx32 x_, fx32 y_, fx32 z_)
{
    x = x_;
    y = y_;
    z = z_;
}
#endif

#ifdef __cplusplus

typedef char Vector3SizeMustBe0xc[sizeof(Vector3) == 0xc ? 1 : -1];
#endif

typedef struct Vector3s {
    s16 x, y, z;
#ifdef __cplusplus

    ~Vector3s()
    { }

    inline Vector3s();
#endif
} Vector3s;

#ifdef __cplusplus
typedef char Vector3SSizeMustBe0x6[sizeof(Vector3s) == 6 ? 1 : -1];
#endif

typedef float f32;
typedef double f64;

typedef volatile unsigned char vu8;
typedef volatile signed char vs8;
typedef volatile unsigned short vu16;
typedef volatile signed short vs16;
typedef volatile unsigned int vu32;
typedef volatile signed int vs32;

typedef int OnYoshiEatReturnVal;

#ifndef __cplusplus
typedef int bool;
#endif

#endif
