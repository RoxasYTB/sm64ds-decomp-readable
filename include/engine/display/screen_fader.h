#ifndef DFADER_C_H
#define DFADER_C_H

#include "base_types.h"

#ifdef __cplusplus
struct dFader_c {
    fx32 curr_interp;
    fx32 speed;

    virtual ~dFader_c();

    virtual void advance_fade() = 0;
    virtual int set_backward_time(u32 frames, u32) = 0;
    virtual int set_forward_time(u32 frames, u32) = 0;
    virtual int  is_at_start() = 0;
    virtual int  is_at_end() = 0;
    virtual int  is_between_start_and_end() = 0;
    virtual void set_to_end() = 0;
    virtual void set_to_start() = 0;

    void advance_interp();
};

typedef char DFaderCSizeMustBe0xc[sizeof(dFader_c) == 0xc ? 1 : -1];
#else

struct dFader_c {
    void*  vtable;
    fx32 curr_interp;
    fx32 speed;
};
#endif

#endif
