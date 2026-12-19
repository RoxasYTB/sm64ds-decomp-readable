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
    Ov007VecTween *eyeTween;
    Ov007VecTween *targetTween;
    Ov007Tween *distanceTween;
    Matrix4x3 viewMatrix;
    int projMatrix[16];
    int scaleW;

    unsigned char viewportMinX;
    unsigned char viewportMaxX;
    unsigned char viewportMinY;
    unsigned char viewportMaxY;
    long long aspect;
    int nearZ;
    int farZ;
    int wordCC;
    int wordD0;
    unsigned short fovy;
#ifdef __cplusplus
    void PlaceScreenFadeModel();
#endif
} Ov007Camera;

typedef char Ov007Camera_aspect_must_be_at_0xbc[(int)&((Ov007Camera *)0)->aspect == 0xbc ? 1 : -1];
typedef char Ov007Camera_fovy_must_be_at_0xd4[(int)&((Ov007Camera *)0)->fovy == 0xd4 ? 1 : -1];
typedef char Ov007Camera_size_must_be_0xd8[sizeof(Ov007Camera) == 0xd8 ? 1 : -1];

#endif
