#ifndef DAHANACHAN_C_H
#define DAHANACHAN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_material_anim.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daHanachan_c : dEnemyBase_c {
    struct State {
        void (daHanachan_c::*mInit)();
        void (daHanachan_c::*mMain)();
        const char *mName;
    };

    dExtAnmModel_c mAnmModels[5];
    dExtAnmMaterial_c mMaterialChangers[5];
    dExtAnmTexPat_c mTextureSequences[5];
    Vector3 mSegmentPos[5];
    Vector3 mSegmentScale[5];
    Vector3s mSegmentRot[5];
    u8  pad_462[0x2];
    s32 mSegmentSpacing[5];
    dCcAcPos_c mdCc_cs1[5];
    dCcAcPos_c mdCc_cs2[5];
    s16 mSegmentBouncePhase[5];
    u8  mSegmentBounceTimer[5];
    u8  pad_707[0x1];
    dBgCh_Actr mWithMeshClsn;

    s32 mState;
    daPly_c *mPlayer;
    Vector3 mHomePos;
    s16 mTargetAngleY;
    u8  mStateTimer;
    u8  mHealth;
    u8  mDeathDelay;
    u8  mDeathSegment;
    u8  mIntroDone;
    u8  mFalling;
    u8  mDefeated;
    u8  mDriveCamera;
    u8  mStarID;
    u8  mStarTrackID;
    void *mParticle;

    virtual ~daHanachan_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void StateDamageStartMain();
    void StateDamageStartInit();
    void StateDamageWaitMain();
    void StateDamageWaitInit();
    void StateDamageStopMain();
    void StateDamageStopInit();
    void StateDeadMain();
    void StateDeadInit();
    void StateDamageTalkMain();
    void StateDamageTalkInit();
    void StateDamageMain();
    void StateDamageInit();
    void StateMoveMain();
    void StateMoveInit();
    void StateMoveStartMain();
    void StateMoveStartInit();
    void StateMoveStopMain();
    void StateMoveStopInit();
    void StateDemoCallMain();
    void StateDemoCallInit();
    void StateDemoWaitMain();
    void StateDemoWaitInit();
    void SetState(int state);
    void ExecState();
    int  IsStompedBy(dCcAcPos_c *cyl, dActor_c *actor);
    void HandlePlayerHits();
    void UpdateSegments();
    void UpdateSegmentModels();
};

typedef char daHanachan_c_size_must_be_0x8e8[sizeof(struct daHanachan_c) == 0x8e8 ? 1 : -1];

#endif
