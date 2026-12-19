#include "base_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"

u16 FX_Atan2(fx32 x, fx32 y)
{
    u32 is_positive, rounding, denom_value, numer_value;
    if (x > 0) {
        if (y > 0) {
            if (y > x) {
                numer_value = x;
                denom_value = y;
                rounding = 0;
                is_positive = 1;
            } else if (y < x) {
                numer_value = y;
                denom_value = x;
                rounding = DEG(90);
                is_positive = 0;
            } else {
                return DEG(45);
            }
        } else if (y < 0) {
            y = -y;
            if (y < x) {
                numer_value = y;
                denom_value = x;
                rounding = DEG(90);
                is_positive = 1;
            } else if (y > x) {
                numer_value = x;
                denom_value = y;
                rounding = DEG(180);
                is_positive = 0;
            } else {
                return DEG(135);
            }
        } else {
            return DEG(90);
        }
    } else if (x < 0) {
        x = -x;
        if (y < 0) {
            y = -y;
            if (y > x) {
                numer_value = x;
                denom_value = y;
                rounding = -DEG(180);
                is_positive = 1;
            } else if (y < x) {
                numer_value = y;
                denom_value = x;
                rounding = -DEG(90);
                is_positive = 0;
            } else {
                return DEG(225);
            }
        } else if (y > 0) {
            if (y < x) {
                numer_value = y;
                denom_value = x;
                rounding = -DEG(90);
                is_positive = 1;
            } else if (y > x) {
                numer_value = x;
                denom_value = y;
                rounding = 0x0;
                is_positive = 0;
            } else {
                return DEG(315);
            }
        } else {
            return DEG(270);
        }
    } else {
        if (y >= 0)
            return 0x0;
        else
            return DEG(180);
    }
    if (denom_value == 0x0)
        return 0x0;
    if (is_positive)
        return (rounding + FX_AtanTable_[FX_Div(numer_value, denom_value) >> 5]);
    else
        return (rounding - FX_AtanTable_[FX_Div(numer_value, denom_value) >> 5]);
}
