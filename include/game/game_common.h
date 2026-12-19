#ifndef COMMON_H
#define COMMON_H
#include "base_types.h"
#include "engine/math/matrix_types.h"

#ifndef VECTOR3_16_DEFINED
#define VECTOR3_16_DEFINED
struct Vector316 {
    s16 x, y, z;
};
#endif

typedef struct Vector316 Vector316;

#endif
