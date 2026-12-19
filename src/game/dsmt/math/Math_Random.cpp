//cpp
#include "nitro/fx/fx_cp.h"
#include "msl/stdlib.h"
#include "Ov007Fixed.h"

extern "C" {
/* A pseudo-random value in [0, n): n times MSL rand's 15-bit draw,
 * over 0x8000 (RAND_RANGE). */
int Math_Random(int n) {
    int r = rand();
    return FX_DivS32(n * r, RAND_RANGE);
}
}
