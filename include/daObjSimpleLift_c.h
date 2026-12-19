#ifndef DAOBJSIMPLELIFT_C_H
#define DAOBJSIMPLELIFT_C_H

#include "types.h"
#include "dBgW_KcMbg.h"

#include "dBgActor_c.h"

struct daObjSimpleLift_c : dBgActor_c {
    u8 mPauseTimer;
    u8  pad_31f[0x1];
    u16 mMoveTimer;
    u8 mVariant;

    virtual ~daObjSimpleLift_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    Vector3 mBasePos;
};

typedef char daObjSimpleLift_c_size_must_be_0x330[sizeof(daObjSimpleLift_c) == 0x330 ? 1 : -1];

#endif
