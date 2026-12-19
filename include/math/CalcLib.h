#ifndef SM64DS_MATH_CALCLIB_H
#define SM64DS_MATH_CALCLIB_H

#include "common.h"
#include "math/Vec3.h"

#ifdef __cplusplus
#include "math/Approach.h"

extern "C" {
#endif

unsigned short DecIfAbove0_Short(unsigned short *);
unsigned char DecIfAbove0_Byte(unsigned char *);

int AngleDiff(int, int);
int ApproachAngle(short *, short, int, int, int);
void ApproachAsymptotic(int *, int, int, int);
int ApproachAsymptoticMinStep(int *, int, int, int, int);

void RandomState_Seed(int *, int);
int RandomIntInternal(int *);

#ifdef __cplusplus
}
#endif

#endif
