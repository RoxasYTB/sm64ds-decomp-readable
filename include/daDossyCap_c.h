#ifndef DADOSSYCAP_C_H
#define DADOSSYCAP_C_H

#include "CapIcon.h"
#include "dExtSimpleModel_c.h"
#include "dCcAc_c.h"
#include "dActor_c.h"

struct daDossy_c;

struct daDossyCap_c : dActor_c {
    dCapIcon_c         mCapIcon;
    dExtSimpleModel_c mModel;
    dCcAc_c mdCcAc_c;

    daDossy_c *mCarrier;
    u8                 pad_178[0xc];

    virtual ~daDossyCap_c() {}

    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual int OnYoshiTryEat();

    int ReleaseCapIfTouched();
    void UpdateModelMatrix();

    int IsRealCap();
};

typedef char daDossyCap_c_size_must_be_0x184[
    sizeof(daDossyCap_c) == 0x184 ? 1 : -1];

#endif
