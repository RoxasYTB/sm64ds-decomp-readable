#ifndef DFDCOLOR_C_H
#define DFDCOLOR_C_H

#include "engine/display/fader_brightness.h"

struct dFdColor_c : dFdBrightness_c {
    u16 color;

    dFdColor_c(fx32 initial = 0x1000);

    virtual ~dFdColor_c();
    virtual void advance_fade();
};

inline dFdColor_c::dFdColor_c(fx32 initial)
    : dFdBrightness_c(initial)
{
    color = 0;
}

typedef char DFdColorCSizeMustBe0x10[sizeof(dFdColor_c) == 0x10 ? 1 : -1];

#endif
