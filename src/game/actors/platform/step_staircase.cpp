#pragma defer_codegen off

#include "game/actors/platform/step_staircase.h"
#include "game/stage/stage_events.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define OBJ_DORIFU_NUM_PLANK_CLSN 5
#define OBJ_DORIFU_NUM_PLANK_MODELS 5
#define OBJ_DORIFU_LAST_PLANK 4

#define OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES 2
#define OBJ_DORIFU_INIT_RESOURCES_STEP_TIMER_FRAMES 2

#define OBJ_DORIFU_EVENT_BIT_PARAM_MASK 15

enum {
    STATE_AWAIT_EVENT_SET = 0,
    STATE_STEP_DOWN = 1,
    STATE_AWAIT_EVENT_CLEAR = 2,
    STATE_STEP_UP = 3
};

void daObjDorifu_c_EmitDeletingDestructor(daObjDorifu_c *p) {
    delete p;
}

void daObjDorifu_c_EmitDestructor(daObjDorifu_c *p) {
    p->~daObjDorifu_c();
}

s32 daObjDorifu_c::CleanupResources(daObjDorifuResources *resources) {
    for (s32 i = 0; i < OBJ_DORIFU_NUM_PLANK_CLSN; ++i) {
        if (mPlankClsn[i].IsEnabled())
            mPlankClsn[i].Disable();
        resources[i].modelFile->Release();
        resources[i].clsnFile->Release();
    }
    return 1;
}

s32 daObjDorifu_c::Render() {
    mPlankModels[mActivePlank].Render(0);
    return 1;
}

s32 daObjDorifu_c::Behavior() {
    int i;

    switch (mState) {
    case STATE_AWAIT_EVENT_SET:
        if (Event::GetBit(mEventBit))
            mState = STATE_STEP_DOWN;
        break;
    case STATE_STEP_DOWN:
        if (DecIfAbove0_Byte(&mStepTimer) == 0) {
            mActivePlank--;
            mStepTimer = OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES;
        }
        if (mActivePlank == 0) {
            mActivePlank = 0;
            mState = STATE_AWAIT_EVENT_CLEAR;
        }
        break;
    case STATE_AWAIT_EVENT_CLEAR:
        if (Event::GetBit(mEventBit) == 0)
            mState = STATE_STEP_UP;
        break;
    case STATE_STEP_UP:
        if (DecIfAbove0_Byte(&mStepTimer) == 0) {
            mActivePlank++;
            mStepTimer = OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES;
        }
        if (mActivePlank >= OBJ_DORIFU_LAST_PLANK) {
            mActivePlank = OBJ_DORIFU_LAST_PLANK;
            mState = STATE_AWAIT_EVENT_SET;
        }
        break;
    }

    for (i = 0; i < OBJ_DORIFU_NUM_PLANK_CLSN; i++) {
        if (i == mActivePlank) {
            if (!mPlankClsn[i].IsEnabled())
                mPlankClsn[i].Enable(this);
        } else {
            if (mPlankClsn[i].IsEnabled())
                mPlankClsn[i].Disable();
        }
    }
    return 1;
}

s32 daObjDorifu_c::InitResources(daObjDorifuResources *resources) {
    s32 i;
    s32 j;
    Matrix4x3 *sourceMat;
    dExtSimpleModel_c *modelDst;
    dBgW_KcMbg *clsn;
    daObjDorifuResources *clsnResource = resources;

    for (i = 0; i < OBJ_DORIFU_NUM_PLANK_MODELS; ++i)
        mPlankModels[i].SetFile(dExtSimpleModel_c::LoadFile(*resources[i].modelFile), 1, -1);

    mActivePlank = OBJ_DORIFU_LAST_PLANK;
    mStepTimer = OBJ_DORIFU_INIT_RESOURCES_STEP_TIMER_FRAMES;
    mEventBit = param1 & OBJ_DORIFU_EVENT_BIT_PARAM_MASK;
    Matrix4x3_FromRotationY(&mPlankModels[0].mat4x3, mAngle.y);
    mPlankModels[0].mat4x3.t.x = mPos.x >> 3;
    mPlankModels[0].mat4x3.t.y = mPos.y >> 3;
    mPlankModels[0].mat4x3.t.z = mPos.z >> 3;
    mPlatformMat = mPlankModels[0].mat4x3;
    mPlatformMat.t.x = mPos.x;
    mPlatformMat.t.y = mPos.y;
    mPlatformMat.t.z = mPos.z;

    j = 0;
    sourceMat = &mPlankModels[0].mat4x3;
    modelDst = mPlankModels;
    clsn = mPlankClsn;
    for (; j < OBJ_DORIFU_NUM_PLANK_MODELS; ++j) {
        modelDst->mat4x3 = *sourceMat;
        clsn->SetFile(dBgW_Kc::LoadFile(*clsnResource->clsnFile), mPlatformMat, FX32_CONST(1.0), mAngle.y,
                      *clsnResource->clps);
        if (j == mActivePlank)
            clsn->Enable(this);
        modelDst++;
        clsnResource++;
        clsn++;
    }
    return 1;
}
