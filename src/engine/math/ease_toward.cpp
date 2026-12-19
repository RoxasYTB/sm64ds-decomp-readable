#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
void approach_asymptotic(int* p, int target, int scale, int max)
{
    int delta;
    int d;
    if (*p == target)
        return;
    d = target - *p;
    delta = FX_MUL(d, scale);
    if (delta > max) {
        delta = max;
    } else if (delta < -max) {
        delta = -max;
    }
    *p += delta;
}
