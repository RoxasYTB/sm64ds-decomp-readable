#ifndef DALUIGI_C_H
#define DALUIGI_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/math/matrix_types.h"

struct daPly_c;
struct daLuigiState;

struct daLuigi_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    dExtAnmTexPat_c mTextureSequences[2];
    daLuigiState *mState;
    Matrix4x3 mShadowMatrix;

    virtual ~daLuigi_c() {}
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    int SetState(daLuigiState *state, daPly_c *player);
    int EnterMirror(daPly_c *player);
    int ExecuteMirror(daPly_c *player);
    static void RequestAppearFade();
};

typedef char daLuigi_c_size_must_be_0x20c[sizeof(daLuigi_c) == 0x20c ? 1 : -1];

typedef int (daLuigi_c::*daLuigiStateFn)(daPly_c *player);
struct daLuigiState {
    daLuigiStateFn enter;
    daLuigiStateFn execute;
};

#endif
