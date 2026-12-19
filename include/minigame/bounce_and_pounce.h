#ifndef DSCMGJUMP_C_H
#define DSCMGJUMP_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/bounce_mario_model.h"
#include "engine/model/model_simple.h"
#include "minigame/shy_guy_host.h"

struct dScMgJump_c : dScMgD3DBase_c {
    virtual ~dScMgJump_c() {}

    s32 InitResources();
    virtual void StartRound(int arg);
    virtual int  CanEndState(int mode);
    s32 CleanupResources();
    s32 Behavior();
    s32 Render();

    void State_Idle();
    void State_Final();
    void BeginFinal();
    void State_Result();
    void State_End();
    void BeginEnd();
    void State_Play();
    void BeginPlay();
    void State_Intro();
    void BeginIntro();

    void (dScMgJump_c::*mState)();
    s32 mAccum;
    s32 mAccumStep;
    s16 mStateTimer;
    u8 pad_5016[0x6];
    dExtSimpleModel_c mModel;
    dMgJump3DMario_c mPlayers[3];
    Heyho mHeyhos[6];
};

typedef char dScMgJump_c_size_must_be_0x5834[sizeof(dScMgJump_c) == 0x5834 ? 1 : -1];

#endif
