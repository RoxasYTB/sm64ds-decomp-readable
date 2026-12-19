#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
void approach_asymptotic(int* cursor, int goal, int scale, int max)
{
    int delta;
    int d;
    if (*cursor == goal)
        return;
    d = goal - *cursor;
    delta = FX_MUL(d, scale);
    if (delta > max) {
        delta = max;
    } else if (delta < -max) {
        delta = -max;
    }
    *cursor += delta;
}
