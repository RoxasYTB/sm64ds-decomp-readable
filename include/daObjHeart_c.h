#ifndef DAOBJHEART_C_H
#define DAOBJHEART_C_H

#include "types.h"
#include "dActor_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"

struct daObjHeart_c : dActor_c {
    dExtAnmModel_c mAnmModel;

    dCcAc_c mdCcAc_c;

    s32 mAnimSpeed;
    u8 mHealTimer;
    u8 mWasTouched;

    virtual ~daObjHeart_c();
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelMatrix();
};

typedef char daObjHeart_c_size_must_be_0x174[sizeof(daObjHeart_c) == 0x174 ? 1 : -1];

#endif
