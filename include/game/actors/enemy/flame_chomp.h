#ifndef DAKRPA_C_H
#define DAKRPA_C_H

#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/actor/game_actor.h"

struct daKrpa_c;
typedef void (daKrpa_c::*daKrpaStateMethod)();

struct daKrpaState {
    daKrpaStateMethod init;
    daKrpaStateMethod behavior;
};

typedef char daKrpaState_size_must_be_0x10[sizeof(daKrpaState) == 0x10 ? 1 : -1];

struct daKrpaFrameController {
    u32 mode;
    const u32 *frames;
    u32 count;
    u32 cursor;

    void SetFrames(const u32 *frames, u32 count, u32 mode);
    u32 NextFrame();
};

typedef char
    daKrpaFrameController_size_must_be_0x10[sizeof(daKrpaFrameController) == 0x10 ? 1 : -1];

struct daKrpa_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    Matrix4x3 mMatrix;
    daKrpaFrameController mFrameController;
    daKrpaState *mStateMethods;
    s32 mStateIndex;
    daPly_c *mPlayer;

    fx32 mGroundDistance;
    u8 mStateTimer;
    u8 pad_3ad[0x3];

    virtual ~daKrpa_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
    virtual int OnYoshiTryEat();

    void HandlePlayerHit();
    void TrackClosestPlayer();
    void UpdateModelAndShadow();
    int ExecuteKnockedAway();
    int EnterKnockedAway();
    int ExecuteEaten();
    int EnterEaten();
    int ExecuteSpit();
    int EnterSpit();
    int ExecuteIdle();
    int EnterIdle();
    void ExecuteState();
    void EnterState();
    void ChangeState(int state);
};

typedef char daKrpa_c_size_must_be_0x3b0[sizeof(daKrpa_c) == 0x3b0 ? 1 : -1];

#endif
