#ifndef DASOUNDOBJ_C_H
#define DASOUNDOBJ_C_H

#include "types.h"
#include "dActor_c.h"

struct daSoundObj_c : dActor_c {
    s32 mSoundID;
    s32 mVolume;
    u16 mCounter;
    u16 mCounterLimit;
    bool mLoop;
    u8  pad_0e1[0x3];

    virtual ~daSoundObj_c() {}

    virtual int InitResources();
    virtual int Behavior();
};

typedef char daSoundObj_c_size_must_be_0xe4[sizeof(daSoundObj_c) == 0xe4 ? 1 : -1];

#endif
