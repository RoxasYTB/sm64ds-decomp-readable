#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
void ApproachAsymptotic(int *p, int target, int scale, int max)
{
    int delta;
    int d;
    if (*p == target) return;
    d = target - *p;
    delta = FX_MUL(d, scale);
    if (delta > max) {
        delta = max;
    } else if (delta < -max) {
        delta = -max;
    }
    *p += delta;
}
