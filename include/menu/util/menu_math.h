#ifndef DSMT_MATH_H
#define DSMT_MATH_H

#include "base_types.h"
#include "menu/util/tween.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_types.h"

struct Vector316;

#ifdef __cplusplus
extern "C" {
#endif

void math_find_min_max_indices(int* arr, int count, int* pmin, int* pmax);
int math_find_nearest_point(VecFx32* points, int count, VecFx32* target, int max_distance, int* out_distance);
int math_find_nearest_point_xy(
        int* xs, int* ys, int count, int x, int y, int max_distance, int* out_distance
);
void math_get_point_bounds(
        VecFx32* points,
        int point_count,
        int* out_min_x,
        int* out_max_x,
        int* out_min_y,
        int* out_max_y,
        int* out_min_z,
        int* out_max_z
);
void math_normalize_vectors16(struct Vector316* v, int count, int clamp);
int math_random(int n);
void math_rotate_xyz33(Mat3x3* out, int angle_x, int angle_y, int angle_z);
void math_rotate_zyx(union Mat4x3* mat, int rx, int ry, int rz);
MenuTween* tween_create(s32* out);
void tween_free(void* block);
void tween_reset(MenuTween* tw);
void tween_step_blend(MenuTween* tw);
int tween_update(MenuTween* tween);
MenuVecTween* vec_tween_create(VecFx32* out);
void vec_tween_free(void* block);
int vec_tween_update(MenuVecTween* vec_tween);

#ifdef __cplusplus
}
#endif

int math_split_digits(int value, int digit_count, char* n_digits, int base);

#endif
