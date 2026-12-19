#ifndef DAWATER_TATUMAKI_C_H
#define DAWATER_TATUMAKI_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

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
