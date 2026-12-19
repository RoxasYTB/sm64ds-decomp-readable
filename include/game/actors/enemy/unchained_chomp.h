#ifndef DAWANWAN2_C_H
#define DAWANWAN2_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum { daWanwan2_NUM_LINKS = 6 };

struct ChompState;

struct daWanwan2_c : dEnemyBase_c {
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr        mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModels[6];
    dExtShadowModel_c         mShadowModels[6];
    dExtShadowModel_c         mShadowModel;

    void               *mStatePair;
    u8  pad_66c[0x34];

    s32 mChainTimer;

    s16 mTargetAngle;

    u16 mHaltTimer;

    u16 mMuteSoundTimer;
    u8  pad_6aa[0x2];
    s32 mPathID;
    s32 mNumPathNodes;
    s32 mPathNodeIndex;

    s32 mSpawnParam;
    u8  pad_6bc[0xc];

    u8  mChainEndDone;
    u8  mUnusedAlpha;

    u16 mCoinTimer;
    s32 mUnusedCount;

    s32 mChainEndActorID;
    s32 mUnusedWord;

    Vector3             mLinkPos[6];
    Vector3             mLinkVel[6];
    Vector3s            mUnusedLinkAngles[6];

    s32                 mLinkMinY[6];

    virtual ~daWanwan2_c();

    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();
    int ProbeFloorBelow();
    void UpdateBodyAndLinkMatrices();
    void CheckChompContact();
    void UpdateChainEndActor();
    void UpdateChain();
    int SetState(ChompState *p);
};

typedef char daWanwan2_c_size_must_be_0x7a4[sizeof(daWanwan2_c) == 0x7a4 ? 1 : -1];

#endif
