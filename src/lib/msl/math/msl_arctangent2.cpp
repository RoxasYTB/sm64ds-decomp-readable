typedef int s32;
typedef short s16;

#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/unit_scales.h"

extern "C" {
s32 _fflt(s32 a);
s32 _fls(s32 a, s32 b);
extern unsigned short gArctanTable[];
}

namespace cstd {
s16 atan2(s32 y, s32 x)
{
    s32 r;
    if (y == 0) {
        if (x >= 0)
            r = 0;
        else
            r = DEG(180);
    } else if (x == 0) {
        if (y >= 0)
            r = DEG(90);
        else
            r = DEG(270);
    } else if (y >= 0) {
        if (x >= 0) {
            if (x >= y)
                r = gArctanTable[FX_Div(y, x) >> 2];
            else
                r = DEG(90) - gArctanTable[FX_Div(x, y) >> 2];
        } else {
            if (-x < y)
                r = gArctanTable[FX_Div(-x, y) >> 2] + DEG(90);
            else
                r = DEG(180) - gArctanTable[FX_Div(y, -x) >> 2];
        }
    } else if (_fls(_fflt(x), 0)) {
        if (x <= y)
            r = gArctanTable[FX_Div(-y, -x) >> 2] + DEG(180);
        else
            r = DEG(270) - gArctanTable[FX_Div(-x, -y) >> 2];
    } else {
        if (x < -y)
            r = gArctanTable[FX_Div(x, -y) >> 2] + DEG(270);
        else
            r = -gArctanTable[FX_Div(-y, x) >> 2];
    }
    return (s16)r;
}
}
