#ifndef SM64DS_MATH_VEC3_H
#define SM64DS_MATH_VEC3_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
#include "nitro/fx/fx_vector.h"
extern "C" {
#endif

void vector3_empty_constructor(void);

void vec3_asr(FxVec3*, FxVec3*, int);
void vec3_lsl(FxVec3*, const FxVec3*, int);
int* vec3_asr_in_place(FxVec3*, int);
int* vec3_lsl_in_place(FxVec3*, int);

#ifdef __cplusplus
void vec3_add(VecFx32*, const VecFx32*, const VecFx32*);
#endif
void vec3_sub(FxVec3*, const FxVec3*, const FxVec3*);

void vec3_mul_scalar(FxVec3*, const FxVec3*, int);
void vec3_mul_scalar_in_place(FxVec3*, int);

void vec3_cross(FxVec3*, FxVec3*, FxVec3*);
void vec3_cross_into(FxVec3*, VecFx32*, VecFx32*, VecFx32*);
void vec3_normalize_to(VecFx32*, VecFx32*);
int normalize_vec3_if_non_zero(FxVec3*);

void vec3_rotate_x(FxVec3*, short);
void vec3_rotate_y(FxVec3*, short);
void vec3_rotate_z(FxVec3*, int);
void vec3_rotate_y_and_translate(FxVec3*, const FxVec3*, short, const FxVec3*);

int vec3_approach_horz(FxVec3*, FxVec3*, int);

short vec3_horz_angle(const FxVec3*, const FxVec3*);
fx32 vec3_horz_len(const FxVec3*);

#ifdef __cplusplus
int vec3_dist(const VecFx32*, const VecFx32*);
#endif
int vec3_horz_dist(const FxVec3*, const FxVec3*);
s64 vec3_distance_squared(const FxVec3*, const FxVec3*);

int vec3_equal(const FxVec3*, const FxVec3*);
int vec3_not_equal(const FxVec3*, const FxVec3*);

#ifdef __cplusplus
}
#endif

short vec3_vert_angle(const FxVec3*, const FxVec3*);

#endif
