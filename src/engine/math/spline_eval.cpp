#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

#define SPLINE_ONE_SIXTH_FX16   0x2aab
#define SPLINE_FOUR_SIXTHS_FX16 0xaaab

#define TERM(p, w) ((FX_MUL(p, w) + 8) >> 4)

int slope_is_steep(unsigned int sel, int normal_y)
{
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
    return normal_y <= threshold;
}

int slope_get_slide_loss_factor(int sel)
{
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

int slope_get_slide_accel(int sel)
{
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

void evaluate_cubic_spline(Vector3* out, s32 t, Vector3* p0, Vector3* p1, Vector3* p2, Vector3* p3)
{
    s32 half_t3, rest;
    s32 t16, u, u16;
    s32 t_sq, t_cube, u_sq, u_cube;
    s32 w0, w1, w2, w3;

    if (vec3_equal(p0, p1) != 0 && vec3_equal(p1, p2) != 0 && vec3_equal(p2, p3) != 0) {
        out->x = p0->x;
        out->y = p0->y;
        out->z = p0->z;
        return;
    }
    if (t > FX32_ONE)
        t = FX32_ONE;
    t16 = t << 4;
    t_sq = FX_MUL(t16, t);
    u = FX32_ONE - t;
    t_cube = FX_MUL(t_sq, t);
    u16 = u << 4;
    u_sq = FX_MUL(u16, u);
    u_cube = FX_MUL(u_sq, u);
    half_t3 = (t_cube + 1) >> 1;
    w0 = FX_Div(u_cube, FX32_CONST(6));
    w3 = FX_Div(t_cube, FX32_CONST(6));
    rest = ((t_sq + 1) >> 1) - half_t3;
    w2 = (rest + ((t16 + 1) >> 1)) + SPLINE_ONE_SIXTH_FX16;
    w1 = (half_t3 - t_sq) + SPLINE_FOUR_SIXTHS_FX16;

    out->x = TERM(p0->x, w0) + TERM(p1->x, w1) + TERM(p2->x, w2) + TERM(p3->x, w3);
    out->y = TERM(p0->y, w0) + TERM(p1->y, w1) + TERM(p2->y, w2) + TERM(p3->y, w3);
    out->z = TERM(p0->z, w0) + TERM(p1->z, w1) + TERM(p2->z, w2) + TERM(p3->z, w3);
}
