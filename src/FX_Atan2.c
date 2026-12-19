/* NitroSDK fx_atan.c (pret pokediamond arm9/lib/NitroSDK/src/FX_atan.c):
 * the angle of (x, y) from the +y axis toward +x, as a 16-bit game angle
 * (0x10000 per turn). The quadrant and octant pick a bias and a sign, and
 * the octant's ratio indexes FX_AtanTable_ (FX_AtanTable_.c). Later SDKs return fx16 radians instead.
 * FX_Atan, defined above FX_Atan2 in the SDK file, is dead-stripped here. */

#include "types.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"

u16 FX_Atan2(fx32 x, fx32 y) {
    u32 positive, bias, denominator, numerator;
    if (x > 0) {
        if (y > 0) {
            if (y > x) {
                numerator = x;
                denominator = y;
                bias = 0;
                positive = 1;
            } else if (y < x) {
                numerator = y;
                denominator = x;
                bias = DEG(90);
                positive = 0;
            } else {
                return DEG(45);
            }
        } else if (y < 0) {
            y = -y;
            if (y < x) {
                numerator = y;
                denominator = x;
                bias = DEG(90);
                positive = 1;
            } else if (y > x) {
                numerator = x;
                denominator = y;
                bias = DEG(180);
                positive = 0;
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
                numerator = x;
                denominator = y;
                bias = -DEG(180);
                positive = 1;
            } else if (y < x) {
                numerator = y;
                denominator = x;
                bias = -DEG(90);
                positive = 0;
            } else {
                return DEG(225);
            }
        } else if (y > 0) {
            if (y < x) {
                numerator = y;
                denominator = x;
                bias = -DEG(90);
                positive = 1;
            } else if (y > x) {
                numerator = x;
                denominator = y;
                bias = 0x0;
                positive = 0;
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
    if (denominator == 0x0)
        return 0x0;
    if (positive)
        return (bias + FX_AtanTable_[FX_Div(numerator, denominator) >> 5]);
    else
        return (bias - FX_AtanTable_[FX_Div(numerator, denominator) >> 5]);
}
