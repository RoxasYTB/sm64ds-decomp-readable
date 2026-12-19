#ifndef DAWATER_RING_C_H
#define DAWATER_RING_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dCcAcPos_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dBgCh_Actr.h"

struct daWater_Ring_c : dEnemyBase_c {
    struct State {
        int (daWater_Ring_c::*init)();
        int (daWater_Ring_c::*execute)();
    };

    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    dExtSimpleModel_c mModel;
    dExtAnmTexSRT_c mTextureTransformer;
    const State *mState;

    s32 mWobblePhase;
    s32 mSpinPhase;
    s32 mRingType;
    u8 mOpacity;
    u8 pad_381[0x3];
    s32 mScaleBase;

    s16 mPrevPlayerAngle;
    u8 pad_38a[0x2];

    dActor_c *mSpawner;

    virtual ~daWater_Ring_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void CheckPlayerPass();
    int StatePassed();
    int InitStatePassed();
    int StateActive();
    s32 InitStateActive();
    int SetState(const State *state);
    void UpdateModel();
};

typedef char daWater_Ring_c_size_must_be_0x390[sizeof(daWater_Ring_c) == 0x390 ? 1 : -1];

#endif
