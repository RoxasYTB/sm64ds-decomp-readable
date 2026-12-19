#ifndef DAREDBOMBHEI_C_H
#define DAREDBOMBHEI_C_H

#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "game/actor/game_actor.h"

struct daPly_c;

struct daRedBombhei_c : dActor_c {
    dCcAc_c     mdCcAc_c;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    daPly_c *mTalkPlayer;
    u32         mShutterID;
    Matrix4x3   mShadowMat;
    Vector3     mSavedCamLookAt;
    Vector3     mSavedCamPos;
    s32         mState;
    u8          mCutsceneStep;
    u8          pad_1e9;
    u8          mCannonOpened;
    u8          mMsgPage;
    u16         mPrevMsgPageState;
    u8 mMsgHint;
    u8          pad_1ef;

    virtual ~daRedBombhei_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateCannonOpening();
    void EnterCannonOpening();
    void UpdateTalk();
    void EnterTalk();
    void UpdateIdle();
    void EnterIdle();
    void ChangeState(int state);
    void UpdateState();
    void ShowTalkMessage(int msgID, u8 msgFlag);
    int IsCharacterSpecific();
    int IsRedCoinRole();
    int IsCannonRole();
    int PanCameraToShutter();
    int PanCameraBack();
    int StepCameraPoint(Vector3 *cur, Vector3 *target);
    void UpdateModelTransform();
};

typedef char daRedBombhei_c_size_must_be_0x1f0[
    sizeof(daRedBombhei_c) == 0x1f0 ? 1 : -1];

#endif
