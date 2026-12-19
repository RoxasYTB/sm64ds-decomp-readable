#ifndef SM64DS_MATH_QUATERNION_H
#define SM64DS_MATH_QUATERNION_H

#include "base_types.h"

struct Matrix3x3;
union Matrix4x3;

struct Quaternion {
    fx32 x, y, z, w;
};
typedef char QuaternionSizeMustBe0x10[sizeof(struct Quaternion) == 0x10 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

void quaternion_from_vector3(void *, Vector3 *, Vector3 *);
void quaternion_normalize(int *);
void quaternion_s_lerp(int *, int *, int, int *);
void quaternion_multiply(struct Quaternion *, struct Quaternion *, struct Quaternion *);
void matrix3_x3_from_quaternion(const struct Quaternion *, struct Matrix3x3 *);
void matrix4_x3_from_quaternion(const struct Quaternion *, union Matrix4x3 *);

#ifdef __cplusplus
}
#endif

#endif
