#ifndef DSMT_MATH_H
#define DSMT_MATH_H

#include "base_types.h"
#include "menu/util/tween.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_types.h"

struct Vector3_16;

#ifdef __cplusplus
extern "C" {
#endif

void Math_FindMinMaxIndices(int *arr, int n, int *pmin, int *pmax);
int Math_FindNearestPoint(VecFx32 *points, int count, VecFx32 *target, int maxDistance, int *outDistance);
int Math_FindNearestPointXY(int *xs, int *ys, int count, int x, int y, int maxDistance, int *outDistance);
void Math_GetPointBounds(VecFx32 *points, int pointCount, int *outMinX, int *outMaxX, int *outMinY, int *outMaxY, int *outMinZ, int *outMaxZ);
void Math_NormalizeVectors16(struct Vector3_16 *v, int count, int clamp);
int Math_Random(int n);
void Math_RotateXYZ33(Matrix3x3 *out, int angleX, int angleY, int angleZ);
void Math_RotateZYX(union Matrix4x3 *mat, int rx, int ry, int rz);
Ov007Tween *Tween_Create(s32 *out);
void Tween_Free(void *block);
void Tween_Reset(Ov007Tween *tw);
void Tween_StepBlend(Ov007Tween *tw);
int Tween_Update(Ov007Tween *tween);
Ov007VecTween *VecTween_Create(VecFx32 *out);
void VecTween_Free(void *block);
int VecTween_Update(Ov007VecTween *vecTween);

#ifdef __cplusplus
}
#endif

int Math_SplitDigits(int value, int digitCount, char *digits, int base);

#endif
