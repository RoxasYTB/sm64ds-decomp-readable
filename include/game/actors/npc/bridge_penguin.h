#ifndef DAPGDFDR_C_H
#define DAPGDFDR_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/hitbox_actor.h"

struct daPgDfdr_c : dBgActor_c {
    typedef void (daPgDfdr_c::*StateFunc)();
    struct State {
        StateFunc init;
        StateFunc behavior;
    };

    dExtAnmModel_c mAnmModel;
    dExtAnmTexPat_c mTextureSequence;
    dCcAc_c mdCcAc_c;
    State *mStateTable;
    s32 mIsWalking;
    s32 mDistanceLeft;
    u8 mTimer;
    u8 mStepIndex;
    u8 pad_3da[0x2];

    virtual ~daPgDfdr_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void CallStateBehavior();
    void CallStateInit();
    void SetState(int idx);
    int StateWalk();
    void UpdateModelMatrix();
    void InitStateWalk();
    int StateTurn();
    int InitStateTurn();
};

typedef char daPgDfdr_c_size_must_be_0x3dc[sizeof(daPgDfdr_c) == 0x3dc ? 1 : -1];

#endif

#endif
