//cpp
/* Four free helpers between dPathLiftActor_c
 * and daSCoin_c:
 *
 * - EvaluateCubicSpline: a uniform cubic B-spline through four Vector3
 *   control points, SM64's evaluate_cubic_spline (camera.c). Its one caller
 *   is arm9 MovePointAlongSpline, the path interpolator.
 * - Slope_GetSlideAccel, Slope_GetSlideLossFactor and Slope_IsSteep: the
 *   per-surface slope tables daPly_c.h describes (slide acceleration, slide
 *   loss factor, slope threshold). daPly_c, daObjBlockS_c and
 *   daObjMarioCap_c call them.
 *
 * Not folded: neither neighbour calls or is called by any of the four, so
 * neither dPathLiftActor_c nor daSCoin_c is evidence of an owner. All four
 * are C++ free functions; the other TUs call them by their mangled names. */
#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_cp.h"

#define SPLINE_ONE_SIXTH_FX16   0x2aab /* 1/6 in 16 fractional bits */
#define SPLINE_FOUR_SIXTHS_FX16 0xaaab /* 4/6 in 16 fractional bits */

/* One coordinate's share: p * w, rounded from fx16 back to fx12. */
#define TERM(p, w) ((FX_MUL(p, w) + 8) >> 4)

/* Returns whether the floor normal's Y (normalY) is at most the
 * threshold for surface class sel. */
int Slope_IsSteep(unsigned int sel, int normalY) {
    int threshold;
    switch (sel) {
    case 4: // floor class 4
        threshold = 0xff0; // cos 5 degrees: a floor tilted by more than that is steep
        break;
    case 5: // floor class 5
        threshold = 0xfff; // cos 1.3 degrees
        break;
    case 3: // floor class 3
        threshold = 0xfc1; // cos 10 degrees
        break;
    default:
        threshold = 0xf74; // cos 15 degrees (floor class 0 and anything above 5)
        break;
    case 1:
    case 2: // floor classes 1 and 2
        threshold = 0xf08; // cos 20 degrees
        break;
    }
    return normalY <= threshold;
}

/* Returns the slide loss factor (fx12) for surface class sel. */
int Slope_GetSlideLossFactor(int sel) {
    switch (sel) {
    case 4: // floor class 4 and 5 share this entry
    case 5: // floor class 5, same as class 4
        return 0xfae; // 0.98
    case 3: // floor class 3
        return 0xf5c; // 0.96
    default:
    case 0:
        return 0xeb8; // 0.92
    case 1:
    case 2: // floor classes 1 and 2
        return 0xeb8; // 0.92
    }
}

/* Returns the slide acceleration (fx12) for surface class sel. */
int Slope_GetSlideAccel(int sel) {
    switch (sel) {
    case 4: // floor class 4 and 5 share this entry
    case 5: // floor class 5, same as class 4
        return FX32_CONST(10);
    case 3: // floor class 3
        return FX32_CONST(8);
    case 0:
    default:
        return FX32_CONST(7);
    case 1:
    case 2: // floor class 2, same as class 1
        return FX32_CONST(5);
    }
}

/* out = the B-spline point at t (fx12, clamped to 1.0) on the segment
 * p1..p2, with p0 and p3 as the outer control points. The weights are
 * u^3/6, (3t^3 - 6t^2 + 4)/6, (-3t^3 + 3t^2 + 3t + 1)/6 and t^3/6 with
 * u = 1 - t, computed in fx16. Four equal points return p0 as is. */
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
