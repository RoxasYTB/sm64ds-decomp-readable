#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

#define spl_ine_one_sixth_fx16   0x2aab
#define spl_ine_four_sixths_fx16 0xaaab

#define TERM(p, w) ((FX_MUL(p, w) + 8) >> 4)

int slope_is_steep(unsigned int segment, int normal_y)
{
    s32 wrap_limit;
    switch (segment) {
        case 4:
            wrap_limit = 0xff0;
            break;
        case 5:
            wrap_limit = 0xfff;
            break;
        case 3:
            wrap_limit = 0xfc1;
            break;
        default:
            wrap_limit = 0xf74;
            break;
        case 1:
        case 2:
            wrap_limit = 0xf08;
            break;
    }
    return normal_y <= wrap_limit;
}

int slope_get_slide_loss_factor(int segment)
{
    switch (segment) {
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

int slope_get_slide_accel(int segment)
{
    switch (segment) {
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

void evaluate_cubic_spline(FxVec3* out, s32 t, FxVec3* point0, FxVec3* point1, FxVec3* point2, FxVec3* point3)
{
    s32 half_t3, rest;
    s32 t16, u, u16;
    s32 t_sq, t_cube, u_sq, u_cube;
    s32 w0, w1, w2, w3;

    if (vec3_equal(point0, point1) != 0 && vec3_equal(point1, point2) != 0
        && vec3_equal(point2, point3) != 0) {
        out->x = point0->x;
        out->y = point0->y;
        out->z = point0->z;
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
    w2 = (rest + ((t16 + 1) >> 1)) + spl_ine_one_sixth_fx16;
    w1 = (half_t3 - t_sq) + spl_ine_four_sixths_fx16;

    out->x = TERM(point0->x, w0) + TERM(point1->x, w1) + TERM(point2->x, w2) + TERM(point3->x, w3);
    out->y = TERM(point0->y, w0) + TERM(point1->y, w1) + TERM(point2->y, w2) + TERM(point3->y, w3);
    out->z = TERM(point0->z, w0) + TERM(point1->z, w1) + TERM(point2->z, w2) + TERM(point3->z, w3);
}
