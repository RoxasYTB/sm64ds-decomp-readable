#ifndef DAOBJ1UPLOGO_C_H
#define DAOBJ1UPLOGO_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"

struct daObj1UpLogo_c : dActor_c {
    dExtSimpleModel_c mModel;

    dExtAnmTexPat_c mTextureSequence;

    s32 mOwnerUniqueID;
    Vector3 mStartPos;
    s32 mFollowOffsetY;

    u16 mDelay;

    u8 mState;
    u8 pad_14f;

    virtual ~daObj1UpLogo_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void SetFollowTarget(dActor_c *);
};

typedef char daObj1UpLogo_c_size_must_be_0x150[sizeof(daObj1UpLogo_c) == 0x150 ? 1 : -1];

#endif
