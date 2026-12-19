#ifndef DAKINOPIO_C_H
#define DAKINOPIO_C_H

#include "base_types.h"

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/math/matrix_types.h"

struct daPly_c;

struct daKinopio_c : dActor_c {
    typedef void (daKinopio_c::*StateFunc)();

    struct State {
        StateFunc init;
        StateFunc main;
        const char *name;
    };

    dCcAc_c mCollider;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mCapTransform;
    Matrix4x3 mShadowTransform;
    u32 mCapUniqueID;
    daPly_c *mTalkPlayer;
    s32 mState;
    s16 mHeadYaw;
    s16 mHeadYawTarget;
    s16 mHeadPitch;
    s16 mHeadPitchTarget;
    u16 mMessageID;
    u8 mTalkFinished;
    u8 mVariant;
    u8 mStarID;
    u8 mOpacity;
    u8 mTargetOpacity;
    u8 mStarReqIndex;

    virtual ~daKinopio_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    int GetMessageID();
    void St_Talk_Main();
    void St_Talk_Init();
    void St_Idle_Main();
    void St_Idle_Init();
    void SetState(s32 state);
    void RunState();
    void UpdateModelPose();
};

typedef char daKinopio_c_State_size_must_be_0x14[
    sizeof(daKinopio_c::State) == 0x14 ? 1 : -1];

typedef char daKinopio_c_size_must_be_0x210[
    sizeof(struct daKinopio_c) == 0x210 ? 1 : -1];

#endif
