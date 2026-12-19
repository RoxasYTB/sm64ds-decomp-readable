#include "nitro/fx/fx_cp.h"
#include "msl/stdlib.h"
#include "Ov007Fixed.h"
#include "dsmt/math.h"

int Math_Random(int n) {
    int r = rand();
    return FX_DivS32(n * r, RAND_RANGE);
}
