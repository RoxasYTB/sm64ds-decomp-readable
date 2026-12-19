#ifndef SM64DS_MATH_VEC3_H
#define SM64DS_MATH_VEC3_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
#include "nitro/fx/fx_vector.h"
extern "C" {
#endif

void Vector3_EmptyConstructor(void);

void Vec3_Asr(Vector3 *, Vector3 *, int);
void Vec3_Lsl(Vector3 *, const Vector3 *, int);
int *Vec3_AsrInPlace(Vector3 *, int);
int *Vec3_LslInPlace(Vector3 *, int);

#ifdef __cplusplus
void Vec3_Add(VecFx32 *, const VecFx32 *, const VecFx32 *);
#endif
void Vec3_Sub(Vector3 *, const Vector3 *, const Vector3 *);

void Vec3_MulScalar(Vector3 *, const Vector3 *, int);
void Vec3_MulScalarInPlace(Vector3 *, int);

void Vec3_Cross(Vector3 *, Vector3 *, Vector3 *);
void Vec3_CrossInto(Vector3 *, VecFx32 *, VecFx32 *, VecFx32 *);
void Vec3_NormalizeTo(VecFx32 *, VecFx32 *);
int NormalizeVec3IfNonZero(Vector3 *);

void Vec3_RotateX(Vector3 *, short);
void Vec3_RotateY(Vector3 *, short);
void Vec3_RotateZ(Vector3 *, int);
void Vec3_RotateYAndTranslate(Vector3 *, const Vector3 *, short, const Vector3 *);

int Vec3_ApproachHorz(Vector3 *, Vector3 *, int);

short Vec3_HorzAngle(const Vector3 *, const Vector3 *);
fx32 Vec3_HorzLen(const Vector3 *);

#ifdef __cplusplus
int Vec3_Dist(const VecFx32 *, const VecFx32 *);
#endif
int Vec3_HorzDist(const Vector3 *, const Vector3 *);
s64 Vec3_DistanceSquared(const Vector3 *, const Vector3 *);

int Vec3_Equal(const Vector3 *, const Vector3 *);
int Vec3_NotEqual(const Vector3 *, const Vector3 *);

#ifdef __cplusplus
}
#endif

short Vec3_VertAngle(const Vector3 *, const Vector3 *);

#endif
