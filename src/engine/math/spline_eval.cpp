#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

#define SPLINE_ONE_SIXTH_FX16   0x2aab
#define SPLINE_FOUR_SIXTHS_FX16 0xaaab

#define TERM(p, w) ((FX_MUL(p, w) + 8) >> 4)

int Slope_IsSteep(unsigned int sel, int normalY) {
    int threshold;
    switch (sel) {
    case 4:
        threshold = 0xff0;
        break;
    case 5:
        threshold = 0xfff;
        break;
    case 3:
        threshold = 0xfc1;
        break;
    default:
        threshold = 0xf74;
        break;
    case 1:
    case 2:
        threshold = 0xf08;
        break;
    }
    return normalY <= threshold;
}

int Slope_GetSlideLossFactor(int sel) {
    switch (sel) {
    case 4:
    case 5:
        return 0xfae;
    case 3:
        return 0xf5c;
    default:
    case 0:
        return 0xeb8;
    case 1:
    case 2:
        return 0xeb8;
    }
}

int Slope_GetSlideAccel(int sel) {
    switch (sel) {
    case 4:
    case 5:
        return FX32_CONST(10);
    case 3:
        return FX32_CONST(8);
    case 0:
    default:
        return FX32_CONST(7);
    case 1:
    case 2:
        return FX32_CONST(5);
    }
}

void EvaluateCubicSpline(Vector3 *out, s32 t, Vector3 *p0, Vector3 *p1, Vector3 *p2, Vector3 *p3) {
    s32 halfT3, rest;
    s32 t16, u, u16;
    s32 tSq, tCube, uSq, uCube;
    s32 w0, w1, w2, w3;

    if (Vec3_Equal(p0, p1) != 0 && Vec3_Equal(p1, p2) != 0 && Vec3_Equal(p2, p3) != 0) {
        out->x = p0->x;
        out->y = p0->y;
        out->z = p0->z;
        return;
    }
    if (t > FX32_ONE)
        t = FX32_ONE;
    t16 = t << 4;
    tSq = FX_MUL(t16, t);
    u = FX32_ONE - t;
    tCube = FX_MUL(tSq, t);
    u16 = u << 4;
    uSq = FX_MUL(u16, u);
    uCube = FX_MUL(uSq, u);
    halfT3 = (tCube + 1) >> 1;
    w0 = FX_Div(uCube, FX32_CONST(6));
    w3 = FX_Div(tCube, FX32_CONST(6));
    rest = ((tSq + 1) >> 1) - halfT3;
    w2 = (rest + ((t16 + 1) >> 1)) + SPLINE_ONE_SIXTH_FX16;
    w1 = (halfT3 - tSq) + SPLINE_FOUR_SIXTHS_FX16;

    out->x = TERM(p0->x, w0) + TERM(p1->x, w1) + TERM(p2->x, w2) + TERM(p3->x, w3);
    out->y = TERM(p0->y, w0) + TERM(p1->y, w1) + TERM(p2->y, w2) + TERM(p3->y, w3);
    out->z = TERM(p0->z, w0) + TERM(p1->z, w1) + TERM(p2->z, w2) + TERM(p3->z, w3);
}
