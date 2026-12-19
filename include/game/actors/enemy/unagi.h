#ifndef DAMORAY_C_H
#define DAMORAY_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_blended.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daMoray_c : dEnemyBase_c {
    struct State {
        int (daMoray_c::*init)();
        int (daMoray_c::*execute)();
    };

    dCcAcPos_c mdCcAcPos_c1;
    dCcAcPos_c mdCcAcPos_c2;
    dBgCh_Actr mWithMeshClsn;
    const State *mState;
    dExtBlendAnmModel_c mBlendAnmModel;

    Matrix4x3 mStarMtx;
    Vector3 mHomePos;

    s32 mCylSegment;
    s32 mUnusedIdleWord;
    s32 mPathID;
    s32 mVariant;
    s32 mPathNodeCount;
    s32 mPathNodeIndex;
    u8  mStarParam;
    u8  pad_415[0x1];
    s16 mStarSpinAngle;
    s16 mSegmentAngle[8];
    s16 mInitAngleX;
    s16 mInitAngleY;
    s16 mInitAngleZ;
    u8  pad_42e[0xe];
    Vector3 mStarPos;
    Vector3 mSegmentPos[7];
    s32 mStarUniqueID;
    u8 pad_4a0[0x10];

    virtual ~daMoray_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    void OnPendingDestroy();

    void UpdateHitCylinders();
    int StateRetreatMain();
    int StateRetreatInit();
    int StatePathSwimMain();
    int StatePathSwimInit();
    int StateLungeMain();
    int StateLungeInit();
    int StateSwimOutMain();
    int StateSwimOutInit();
    int StateDenWaitMain();
    int StateDenWaitInit();
    int SetState(State *state);
    void UpdatePose();
};

typedef char daMoray_c_size_must_be_0x4b0[sizeof(struct daMoray_c) == 0x4b0 ? 1 : -1];

#endif
