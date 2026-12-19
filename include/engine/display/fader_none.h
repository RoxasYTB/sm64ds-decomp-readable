#ifndef DFDDUMMY_C_H
#define DFDDUMMY_C_H
#include "engine/display/fader_color.h"

struct dFdDummy_c : dFdColor_c {
    dFdDummy_c();
    virtual ~dFdDummy_c();
    virtual void advance_fade();
    virtual int set_backward_time(u32 frames, u32);
    virtual int set_forward_time(u32 frames, u32);
};

typedef char DFdDummyCSizeMustBe0x10[sizeof(dFdDummy_c) == 0x10 ? 1 : -1];

#endif
