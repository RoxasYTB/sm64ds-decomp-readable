#ifndef DAMANTA_C_H
#define DAMANTA_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAcPos_c.h"
#include "dBgCh_Actr.h"

struct MantaState;

struct daManta_c : dEnemyBase_c {
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    MantaState *mState;
    u8 pad_374[4];
    s32 mRingCount;
    s32 mPathID;
    s32 mNumNodes;
    s32 mPathNode;
    s32 mStarID;
    s32 mStarDelay;
    u8 pad_390[0xc];
    Vector3 mRingPos;
    dActor_c *mHitRing;
    s32 mRingIDs[0x14];
    s32 mRingWrite;
    s32 mRingRead;

    virtual ~daManta_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void HurtTouchingPlayer();
    int ExecuteSwim();
    int EnterSwim();
    int ChangeState(MantaState *state);
    void UpdateModelAndRingPos();
};

typedef char daManta_c_size_must_be_0x404[sizeof(daManta_c) == 0x404 ? 1 : -1];

#endif
