#ifndef DABTFLY_C_H
#define DABTFLY_C_H
#include "types.h"
#include "dExtAnmModel_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"
#include "dCcAcPos_c.h"
#include "dActor_c.h"

struct daBtfly_c : dActor_c {
    dExtAnmModel_c mAnmModel;

    dExtSimpleModel_c mModel;

    dExtShadowModel_c mShadowModel1;

    dExtShadowModel_c mShadowModel2;

    dBgCh_Actr mWithMeshClsn;

    dCcAcPos_c mdCcAcPos_c;

    Vector3 mHomePos;
    s32 mScale;             

    s32 mState;             

    s32 mStateTimer;        

    s16 mWanderAngle;       

    u16 mFlutterPhase;      

    u8  mKind;              

    u8 mUseAnimModel;       

#ifdef __cplusplus
    virtual ~daBtfly_c();
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    void State0();
    void State1();
    void State2();
    void State3();
    void State4();
    void State5();
    void State6();
    void State7();
#endif
};

typedef char Butterfly_size_must_be_0x3f4[sizeof(struct daBtfly_c) == 0x3f4 ? 1 : -1];

#endif
