#ifndef DFADER_C_H
#define DFADER_C_H

#include "base_types.h"

#ifdef __cplusplus
struct dFader_c {
    fx32 currInterp;
    fx32 speed;

    virtual ~dFader_c();

    virtual void AdvanceFade() = 0;
    virtual int SetBackwardTime(u32 frames, u32) = 0;
    virtual int SetForwardTime(u32 frames, u32) = 0;
    virtual int  IsAtStart() = 0;
    virtual int  IsAtEnd() = 0;
    virtual int  IsBetweenStartAndEnd() = 0;
    virtual void SetToEnd() = 0;
    virtual void SetToStart() = 0;

    void AdvanceInterp();
};

typedef char dFader_c_size_must_be_0xc[sizeof(dFader_c) == 0xc ? 1 : -1];
#else

struct dFader_c {
    void*  vtable;
    fx32 currInterp;
    fx32 speed;
};
#endif

#endif
