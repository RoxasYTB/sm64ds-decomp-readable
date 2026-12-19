#ifndef DAOBJCLOCK_C_H
#define DAOBJCLOCK_C_H

#include "types.h"
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"

#ifdef __cplusplus

struct daObjClock_c : dActor_c {
    dExtSimpleModel_c mModel;
    u8 mHandIndex;
    u8 pad_125[0x3];

    virtual ~daObjClock_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModelTransform();
};

typedef char daObjClock_c_size_must_be_0x128[sizeof(daObjClock_c) == 0x128 ? 1 : -1];

#endif

#endif
