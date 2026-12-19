#ifndef DAONMS_C_H
#define DAONMS_C_H
#include "base_types.h"

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/path/path_cursor.h"

struct daOnms_c : dBgActor_c {
    dActor_c *mPlayerActor;
    dBgCh_Actr mWithMeshClsn;
    s16 mTumbleVelX;
    s16 mTumbleVelY;
    s16 mTumbleVelZ;
    u8 pad_4e6[0x2];
    dCcAcPos_c mdCcAcPos_c;
    Matrix4x3 mBaseMtx;
    Vector3 mRestPos;               
    u16 mStateTimer;
    u8 pad_566[0x2];
    s32 mMoveDir;
    s32 *mMoveSeq;
    s32 mMoveSeqIndex;
    u8 mMoveKind;
    u8 mOrientBits;
    u8 mTumbling;
    u8 mRollDone;
    s32 mPathNodeCount;
    s32 mPathNodeIndex;
    Vector3 mPathNode;
    PathPtr mPathPtr;

    virtual ~daOnms_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void NextPathNode();
    void SyncColliderToModel();
    void StateLand();
    void StateSitStill();
    void StateRollPosZ();
    void StateRollNegZ();
    void StateRollNegX();
    void StateRollPosX();
    void StateKnocked();
    int  StateBounce();
    void StateSink();

    void NextMove();
    void Roll(s32 stepZ, s32 stepX, s32 pitch, s16 bank);
    void Launch(dActor_c *player, u32 how);
    void CheckPlayerHit();
    void UpdateModelMtx();

    static const s32 sLaunchVertSpeed[3];
    static const s32 sLaunchHorzSpeed[3];
    static const s8  sBankAxis[64];
};

typedef char daOnms_c_size_must_be_0x594[sizeof(struct daOnms_c) == 0x594 ? 1 : -1];

#endif
