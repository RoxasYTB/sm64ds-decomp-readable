#include "nitro/fx/fx_coprocessor.h"
#include "menu/util/menu_math.h"

int math_split_digits(int value, int digit_count, char* n_digits, int base)
{
    int significant = 0;
    int found_first = 0;
    int place_value = 1;
    int i;
    for (i = 0; i < (digit_count - 1); i++) {
        place_value = place_value * base;
    }

    for (i = 0; i < digit_count; i++) {
        int pos = (digit_count - 1) - i;
        n_digits[pos] = FX_DivS32(value, place_value);
        value -= place_value * n_digits[pos];
        place_value = FX_DivS32(place_value, base);
        if (found_first == 0) {
            if (n_digits[pos] != 0) {
                found_first = 1;
                significant = pos + 1;
            } else if (pos > 0) {
                n_digits[pos] = -1;
            }
        }
    }

    return significant;
}
