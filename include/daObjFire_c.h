#ifndef DAOBJFIRE_C_H
#define DAOBJFIRE_C_H

#include "types.h"
#include "dActor_c.h"
#include "dCcAc_c.h"

struct daObjFire_c : dActor_c {
    Vector3 mFlamePos;
    u8 mDisappearTimer;
    u8 pad_0e1[0x3];
    dCcAc_c mdCcAc_c;

    virtual ~daObjFire_c() {}
    virtual int InitResources();
    virtual int Behavior();
    virtual s32 OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
};

typedef char daObjFire_c_size_must_be_0x118[sizeof(daObjFire_c) == 0x118 ? 1 : -1];

#endif
