#ifndef DABASABASA_C_H
#define DABASABASA_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daBasabasa_c : dEnemyBase_c {
    struct State {
        int (daBasabasa_c::*enter)();
        int (daBasabasa_c::*execute)();
    };

    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel1;
    dExtAnmModel_c mAnmModel2;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMatrix;
    State *mCurrentState;
    Vector3 mHomePos;
    s32 mPerchTimer;
    s16 mTargetAngleY;
    u8 pad_436[0x6];
    u8 mIsFlying;

    virtual ~daBasabasa_c();

    virtual s32 OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32 OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void CheckTouch();
    void UpdateModelTransform();

    int SetState(State *state);
    int EnterReturn();
    int ExecuteReturn();
    int EnterChase();
    int ExecuteChase();
    int EnterDrop();
    int ExecuteDrop();
    int EnterPerch();
    int ExecutePerch();
};

typedef char daBasabasa_c_size_must_be_0x440[sizeof(daBasabasa_c) == 0x440 ? 1 : -1];

#endif
