#ifndef SM64DS_MATH_CALCLIB_H
#define SM64DS_MATH_CALCLIB_H

#include "game/game_common.h"
#include "engine/math/vector3.h"

#ifdef __cplusplus
#include "engine/math/approach_helpers.h"

extern "C" {
#endif

unsigned short dec_if_above0_short(unsigned short *);
unsigned char dec_if_above0_byte(unsigned char *);

int AngleDiff(int, int);
int approach_angle(short *, short, int, int, int);
void approach_asymptotic(int *, int, int, int);
int approach_asymptotic_min_step(int *, int, int, int, int);

void random_state_seed(int *, int);
int random_int_internal(int *);

#ifdef __cplusplus
}
#endif

#endif
