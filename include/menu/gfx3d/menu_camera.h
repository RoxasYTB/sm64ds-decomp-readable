#ifndef OV007_CAMERA_H
#define OV007_CAMERA_H

#include "base_types.h"
#include "engine/math/matrix_types.h"
#include "menu/util/tween.h"

#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 192
#define SCREEN_CENTER_X (SCREEN_WIDTH / 2)
#define SCREEN_CENTER_Y (SCREEN_HEIGHT / 2)

#define CAMERA_TWEENING_EYE      1
#define CAMERA_TWEENING_TARGET   2
#define CAMERA_TWEENING_DISTANCE 4

typedef struct Ov007Camera {
    int word00;
    unsigned int tweening;
    VecFx32 eye;
    VecFx32 target;
    VecFx32 up;
    int distance;
    unsigned short elevation;
    unsigned short azimuth;
    unsigned short half34;
    char pad_36[2];
    Ov007VecTween *eye_tween;
    Ov007VecTween *target_tween;
    Ov007Tween *distance_tween;
    Matrix4x3 view_matrix;
    int proj_matrix[16];
    int scaleW;

    unsigned char viewport_min_x;
    unsigned char viewport_max_x;
    unsigned char viewport_min_y;
    unsigned char viewport_max_y;
    long long aspect;
    int near_z;
    int far_z;
    int word_cc;
    int word_d0;
    unsigned short fovy;
#ifdef __cplusplus
    void place_screen_fade_model();
#endif
} Ov007Camera;

typedef char Ov007CameraAspectMustBeAt0xbc[(int)&((Ov007Camera *)0)->aspect == 0xbc ? 1 : -1];
typedef char Ov007CameraFovyMustBeAt0xd4[(int)&((Ov007Camera *)0)->fovy == 0xd4 ? 1 : -1];
typedef char Ov007CameraSizeMustBe0xd8[sizeof(Ov007Camera) == 0xd8 ? 1 : -1];

#endif
