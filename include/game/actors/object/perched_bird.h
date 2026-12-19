#ifndef DASBIRD_C_H
#define DASBIRD_C_H

#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "game/actor/game_actor.h"
#include "engine/file/shared_file_ref.h"

struct daSBird_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    Vector3 mTargetPos;
    s16 mTargetPitch;
    s16 mTargetYaw;
    s16 mBank;
    u8 pad_172[0x2];
    s32 mFlySpeed;
    u32 mOwnerID;
    s32 mState;
    u8 mIsLeader;
    u8 pad_181[0x3];

    virtual ~daSBird_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void StateSpawnFlock();
    void StateWaitForPlayer();
    void StateLaunchFlock();
    void StateFly();
    void AttachToLeader(int);
};

extern ModelFile gBirdModelFile;
extern AnimFile gBirdFlyAnimationFile;

typedef char daSBird_c_size_must_be_0x184[sizeof(daSBird_c) == 0x184 ? 1 : -1];

#endif
