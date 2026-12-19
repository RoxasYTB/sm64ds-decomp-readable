#ifndef NITRO_FX_FX_H
#define NITRO_FX_FX_H

#ifndef FIXED_POINT_SCALARS_DEFINED
#define FIXED_POINT_SCALARS_DEFINED
typedef signed int fx32;
typedef signed long long fx64;
typedef signed long long fx64c;
typedef signed short fx16;
#endif

typedef struct VecFx32 {
    fx32 x, y, z;
} VecFx32;

typedef struct VecFx16 {
    fx16 x, y, z;
} VecFx16;

typedef struct MtxFx43 {
    fx32 m[4][3];
} MtxFx43;

typedef struct MtxFx33 {
    fx32 m[3][3];
} MtxFx33;

typedef struct MtxFx44 {
    fx32 m[4][4];
} MtxFx44;

#define FX32_SHIFT 12
#define FX32_ONE   ((fx32)0x00001000L)
#define FX32_CAST(x) ((fx32)(x))

#define FX_MUL(v1, rhs) FX32_CAST(((fx64)(v1) * (rhs) + 0x800LL) >> FX32_SHIFT)

#ifdef __cplusplus
extern "C" {
#endif

void FX_Init(void);

#ifdef __cplusplus
}
#endif

#endif
