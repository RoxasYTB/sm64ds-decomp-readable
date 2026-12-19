#include "engine/math/calc.h"

unsigned short dec_if_above0_short(unsigned short* p)
{
    if (*p != 0)
        *p = *p - 1;
    return *p;
}
