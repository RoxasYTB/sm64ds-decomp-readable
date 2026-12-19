#include "nitro/fx/fx_coprocessor.h"
#include "msl/msl_stdlib.h"
#include "menu/util/fixed_point.h"
#include "menu/util/menu_math.h"

int math_random(int n) {
    int r = rand();
    return FX_DivS32(n * r, RAND_RANGE);
}
