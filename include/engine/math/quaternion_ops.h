#ifndef SM64DS_MATH_QUATERNION_H
#define SM64DS_MATH_QUATERNION_H

#include "base_types.h"

struct Mat3x3;
union Mat4x3;

struct QuatFx {
    fx32 x, y, z, w;
};
typedef char QuaternionSizeMustBe0x10[sizeof(struct QuatFx) == 0x10 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

void quaternion_from_vector3(void*, FxVec3*, FxVec3*);
void quaternion_normalize(int*);
void quaternion_s_lerp(int*, int*, int, int*);
void quaternion_multiply(struct QuatFx*, struct QuatFx*, struct QuatFx*);
void matrix3_x3_from_quaternion(const struct QuatFx*, struct Mat3x3*);
void matrix4_x3_from_quaternion(const struct QuatFx*, union Mat4x3*);

#ifdef __cplusplus
}
#endif

#endif
