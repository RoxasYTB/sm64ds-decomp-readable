#ifndef DAOBJ_MIP_KEY_C_H
#define DAOBJ_MIP_KEY_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"

struct daObj_Mip_Key_c;
typedef int (daObj_Mip_Key_c::*MipKeyPMF)();
struct MipKeyState {
    MipKeyPMF enter;
    MipKeyPMF execute;
};

struct daObj_Mip_Key_c : dEnemyBase_c {
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    MipKeyState *mState;
    daPly_c *mPlayer;
    s32 mMipUniqueId;
    s32 mTalkState;
    s32 mWaitForTalk;
    s32 mKeyKind;

    virtual ~daObj_Mip_Key_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void FinishConversation();
    int StateCarried();
    int StateCarriedEnter();
    int StateLoose();
    int StateLooseEnter();
    int ChangeState(MipKeyState *);
    void UpdateModelAndShadow();
};

typedef char daObj_Mip_Key_c_size_must_be_0x1a0[sizeof(daObj_Mip_Key_c) == 0x1a0 ? 1 : -1];

#endif
