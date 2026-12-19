#ifndef DABGSNWMN_C_H
#define DABGSNWMN_C_H
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAcPos_c.h"

struct daBgSnwmn_c : dActor_c {
    dExtSimpleModel_c mModel1;
    dExtSimpleModel_c mModel2;
    dExtAnmTexPat_c mTexSeq;
    dExtShadowModel_c mShadow;
    dCcAcPos_c mCylClsn;

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void UpdateModelTransform();

    virtual ~daBgSnwmn_c() {}
};

typedef char daBgSnwmn_c_size_must_be_0x1f0[sizeof(daBgSnwmn_c) == 0x1f0 ? 1 : -1];

#endif
