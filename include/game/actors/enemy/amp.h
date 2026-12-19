#ifndef DABRQ_C_H
#define DABRQ_C_H

#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/actor/game_actor.h"

struct daBrq_c : dActor_c {
    typedef s32 (daBrq_c::*StateFn)();
    struct State {
        StateFn enter;
        StateFn update;
    };

    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModel;
    dExtAnmTexPat_c mTextureSequence;
    dExtAnmTexSRT_c mTextureTransformer;
    dExtShadowModel_c mShadowModel;
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;

    Matrix4x3 mMat4x3;
    Vector3 mOrbitCenter;
    Vector3 mCylinderOffset;
    State *mStateHandlers;
    s32 mState;
    s32 mTurnSpeed;
    u32 mSoundHandle;
    s16 mOrbitAngle;
    s16 mSpinAngle;
    u8 mStateTimer;
    u8 pad_431[0x3];

    virtual ~daBrq_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void EnterState();
    void UpdateState();
    void SetState(s32 state);
    s32 EnterCooldownState();
    s32 UpdateCooldownState();
    s32 EnterActiveState();
    s32 UpdateActiveState();
    s32 EnterDefeatedState();
    s32 UpdateDefeatedState();
    s32 HandlePlayerCollision();
    void UpdateModelTransform();
};

typedef char daBrq_c_State_size_must_be_0x10[sizeof(daBrq_c::State) == 0x10 ? 1 : -1];
typedef char daBrq_c_size_must_be_0x434[sizeof(daBrq_c) == 0x434 ? 1 : -1];

#endif
