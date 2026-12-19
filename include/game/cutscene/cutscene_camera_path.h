#ifndef CUTSCENESPLINE_H
#define CUTSCENESPLINE_H

#include "base_types.h"

struct Vector3;

struct CutsceneSplinePoint {
    s8 index;
    u8 speed;
    s16 x;
    s16 y;
    s16 z;
};

struct CutsceneSpline {
    u8 numPoints;
    CutsceneSplinePoint *points;
};

int MovePointAlongSpline(Vector3 *, s16 *, s32 *, CutsceneSpline *);

#endif
