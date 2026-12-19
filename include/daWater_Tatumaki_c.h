#ifndef DAWATER_TATUMAKI_C_H
#define DAWATER_TATUMAKI_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "dCcAcPos_c.h"
#include "dExtShadowModel_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dBgCh_Actr.h"

struct daWater_Tatumaki_c : dEnemyBase_c {
    struct State {
        int (daWater_Tatumaki_c::*enter)();
        int (daWater_Tatumaki_c::*execute)();
    };

    const State *mState;
    dExtAnmModel_c mAnmModel;
    dExtAnmTexSRT_c mTextureTransformer;

    s32 mPlayerKilled;
    s32 mUnusedWord;

    s32 mPullHeight;
    s32 mPullRadius;
    Vector3 mPullPos;
    Vector3 mCenter;
    s16 mPullAngle;
    s16 mPullSpin;
    u32 mParticleID;

    virtual ~daWater_Tatumaki_c();

    int StateDrag();
    int InitStateDrag();
    int StateSpin();
    int InitStateSpin();
    int SetState(const State *);
    void UpdateModelMatrix();

    int Behavior();
    int InitResources();
    int Render();
    int CleanupResources();
    void OnPendingDestroy();
};

typedef char daWater_Tatumaki_c_size_must_be_0x1bc[sizeof(daWater_Tatumaki_c) == 0x1bc ? 1 : -1];

#endif
