#ifndef DFDDUMMY_C_H
#define DFDDUMMY_C_H
#include "engine/display/fader_color.h"

struct dFdDummy_c : dFdColor_c {
    dFdDummy_c();
    virtual ~dFdDummy_c();
    virtual void AdvanceFade();
    virtual int SetBackwardTime(u32 frames, u32);
    virtual int SetForwardTime(u32 frames, u32);
};

typedef char dFdDummy_c_size_must_be_0x10[sizeof(dFdDummy_c) == 0x10 ? 1 : -1];

#endif
