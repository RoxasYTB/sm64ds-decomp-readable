#ifndef DSCMGJUMP2_C_H
#define DSCMGJUMP2_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/bounce_mario_model.h"
#include "engine/model/model_simple.h"
#include "minigame/shy_guy_host.h"
#include "minigame/bounce_score_popup.h"

struct dScMgJump2_c : dScMgD3DBase_c {
    virtual ~dScMgJump2_c() {}
    virtual void StartRound(int arg);
    virtual int CanEndState(int mode);

    void (dScMgJump2_c::*mState)();
    dMgJump3DMario_c mPlayers[3];
    Heyho mHeyhos[6];
    Jump2Popup mPopups[0x10];
    dExtSimpleModel_c mModel;
    s32 mTextureOffsetT;
    s32 mTextureScrollRate;
    u32 mParticleID;
    u8 pad_5a70[0x4];
    s16 mStateTimer;
    u16 pad_5a76;

    void State_Idle();
    void State_Result();
    void State_End();
    void BeginEnd();
    void State_Play();
    void BeginPlay();
    void State_Intro();
    void BeginIntro();

    s32 InitResources();
    s32 CleanupResources();
    s32 Behavior();
    s32 Render();
};

typedef char dScMgJump2_c_size_must_be_0x5a78[sizeof(dScMgJump2_c) == 0x5a78 ? 1 : -1];

#endif
