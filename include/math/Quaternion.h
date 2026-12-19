#ifndef SM64DS_MATH_QUATERNION_H
#define SM64DS_MATH_QUATERNION_H

#include "types.h"

union Matrix4x3;

struct Quaternion {
    fx32 x, y, z, w;
};
typedef char Quaternion_size_must_be_0x10[sizeof(struct Quaternion) == 0x10 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

void Quaternion_FromVector3(void *, Vector3 *, Vector3 *);
void Quaternion_Normalize(int *);
void Quaternion_SLerp(int *, int *, int, int *);
void Quaternion_Multiply(void *, void *, void *);
void Matrix4x3_FromQuaternion(const struct Quaternion *, union Matrix4x3 *);

#ifdef __cplusplus
}
#endif

#endif
