#ifndef DFDBRIGHTNESS_C_H
#define DFDBRIGHTNESS_C_H

#include "engine/display/screen_fader.h"

struct dFdBrightness_c : dFader_c {
    dFdBrightness_c(fx32 initial = 0x1000);

    virtual ~dFdBrightness_c();

    virtual void advance_fade();
    virtual int set_backward_time(u32 frames, u32);
    virtual int set_forward_time(u32 frames, u32);
    virtual int  is_at_start();
    virtual int  is_at_end();
    virtual int  is_between_start_and_end();
    virtual void set_to_end();
    virtual void set_to_start();
};

inline dFdBrightness_c::dFdBrightness_c(fx32 initial) {
    curr_interp = initial;
    speed = 0;
}

typedef char DFdBrightnessCSizeMustBe0xc[sizeof(dFdBrightness_c) == 0xc ? 1 : -1];

#endif
