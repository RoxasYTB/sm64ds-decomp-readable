#ifndef DARFLAG_C_H
#define DARFLAG_C_H
#include "dActor_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"

struct daRFlag_c : dActor_c {
    dCcAc_c mdCcAc_c;
    dExtAnmModel_c mAnmModel;
    u16 mVictoryTimer;

    u8 mHasTouchedFlag;
    u8 pad_16f[0x5];
    virtual ~daRFlag_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModelMatrix();
};

typedef char daRFlag_c_size_must_be_0x174[sizeof(struct daRFlag_c) == 0x174 ? 1 : -1];

#endif
