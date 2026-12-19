#ifndef DFDBRIGHTNESS_C_H
#define DFDBRIGHTNESS_C_H

#include "engine/display/screen_fader.h"

struct dFdBrightness_c : dFader_c {
    dFdBrightness_c(fx32 initial = 0x1000);

    virtual ~dFdBrightness_c();

    virtual void AdvanceFade();
    virtual int SetBackwardTime(u32 frames, u32);
    virtual int SetForwardTime(u32 frames, u32);
    virtual int  IsAtStart();
    virtual int  IsAtEnd();
    virtual int  IsBetweenStartAndEnd();
    virtual void SetToEnd();
    virtual void SetToStart();
};

inline dFdBrightness_c::dFdBrightness_c(fx32 initial) {
    currInterp = initial;
    speed = 0;
}

typedef char dFdBrightness_c_size_must_be_0xc[sizeof(dFdBrightness_c) == 0xc ? 1 : -1];

#endif
