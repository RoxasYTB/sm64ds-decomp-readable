//cpp
#include "nitro/fx/fx_cp.h"

/* Splits value into digitCount base-`base` digits, digits[0] the lowest;
 * leading zeros above digits[0] become -1. Returns the count of significant
 * digits (0 for 0). */
int Math_SplitDigits(int value, int digitCount, char *digits, int base) {
    int significant = 0;
    int foundFirst = 0;
    int placeValue = 1;
    int i;
    for (i = 0; i < (digitCount - 1); i++) {
        placeValue = placeValue * base;
    }

    for (i = 0; i < digitCount; i++) {
        int pos = (digitCount - 1) - i;
        digits[pos] = FX_DivS32(value, placeValue);
        value -= placeValue * digits[pos];
        placeValue = FX_DivS32(placeValue, base);
        if (foundFirst == 0) {
            if (digits[pos] != 0) {
                foundFirst = 1;
                significant = pos + 1;
            } else if (pos > 0) {
                digits[pos] = -1;
            }
        }
    }

    return significant;
}
