#ifndef DABTTBK_C_H
#define DABTTBK_C_H
#include "types.h"
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAc_c.h"
#include "dBgCh_Actr.h"

struct daBttBk_c : dActor_c {
    typedef int (daBttBk_c::*StateFunc)();
    struct StateRow {
        StateFunc enter;
        StateFunc update;
    };

    dExtSimpleModel_c mModel;

    dExtShadowModel_c mShadowModel;

    dCcAc_c mdCcAc_c;

    dBgCh_Actr mWithMeshClsn;
    Matrix4x3 mShadowMtx;
    StateRow *mStateRow;
    s32 mState;
    dActor_c *mCarrier;

    virtual ~daBttBk_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
    virtual s32 OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);

    void HandleCollision();
    void UpdateModelTransform();
    int StateYoshiMouthMain();
    int StateYoshiMouthInit();
    int StateCarriedMain();
    int StateCarriedInit();
    int StateFallMain();
    int StateFallInit();
    void UpdateState();
    void EnterState();
    void SetState(int i);
};

typedef char daBttBk_c_size_must_be_0x378[sizeof(daBttBk_c) == 0x378 ? 1 : -1];

#endif
