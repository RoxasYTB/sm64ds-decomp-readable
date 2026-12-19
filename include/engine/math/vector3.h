#ifndef SM64DS_MATH_VEC3_H
#define SM64DS_MATH_VEC3_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
#include "nitro/fx/fx_vector.h"
extern "C" {
#endif

void vector3_empty_constructor(void);

void vec3_asr(Vector3 *, Vector3 *, int);
void vec3_lsl(Vector3 *, const Vector3 *, int);
int *vec3_asr_in_place(Vector3 *, int);
int *vec3_lsl_in_place(Vector3 *, int);

#ifdef __cplusplus
void vec3_add(VecFx32 *, const VecFx32 *, const VecFx32 *);
#endif
void vec3_sub(Vector3 *, const Vector3 *, const Vector3 *);

void vec3_mul_scalar(Vector3 *, const Vector3 *, int);
void vec3_mul_scalar_in_place(Vector3 *, int);

void vec3_cross(Vector3 *, Vector3 *, Vector3 *);
void vec3_cross_into(Vector3 *, VecFx32 *, VecFx32 *, VecFx32 *);
void vec3_normalize_to(VecFx32 *, VecFx32 *);
int normalize_vec3_if_non_zero(Vector3 *);

void vec3_rotate_x(Vector3 *, short);
void vec3_rotate_y(Vector3 *, short);
void vec3_rotate_z(Vector3 *, int);
void vec3_rotate_y_and_translate(Vector3 *, const Vector3 *, short, const Vector3 *);

int vec3_approach_horz(Vector3 *, Vector3 *, int);

short vec3_horz_angle(const Vector3 *, const Vector3 *);
fx32 vec3_horz_len(const Vector3 *);

#ifdef __cplusplus
int vec3_dist(const VecFx32 *, const VecFx32 *);
#endif
int vec3_horz_dist(const Vector3 *, const Vector3 *);
s64 vec3_distance_squared(const Vector3 *, const Vector3 *);

int vec3_equal(const Vector3 *, const Vector3 *);
int vec3_not_equal(const Vector3 *, const Vector3 *);

#ifdef __cplusplus
}
#endif

short vec3_vert_angle(const Vector3 *, const Vector3 *);

#endif
