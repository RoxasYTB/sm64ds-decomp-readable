#include "engine/math/calc.h"

#define RANDOM_LCG_MULTIPLIER 0x19660d
#define RANDOM_LCG_INCREMENT  0x3c6ef35f

int random_int_internal(int* seed) {
    *seed = *seed * RANDOM_LCG_MULTIPLIER + RANDOM_LCG_INCREMENT;
    return *seed;
}
