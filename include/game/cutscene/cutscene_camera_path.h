#ifndef CUTSCENESPLINE_H
#define CUTSCENESPLINE_H

#include "base_types.h"

struct FxVec3;

struct CameraSplinePoint {
    s8 index;
    u8 speed;
    s16 x;
    s16 y;
    s16 z;
};

struct CameraSpline {
    u8 num_points;
    CameraSplinePoint* points;
};

int move_point_along_spline(FxVec3*, s16*, s32*, CameraSpline*);

#endif
