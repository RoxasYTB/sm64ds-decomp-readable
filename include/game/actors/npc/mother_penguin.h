#ifndef DAPGMTHR_C_H
#define DAPGMTHR_C_H
#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

#include "game/actor/game_actor.h"

struct daPgMthr_c : dActor_c {
    typedef int (daPgMthr_c::*StateFunc)();
    struct State {
        StateFunc enter;
        StateFunc update;
    };

    dExtAnmModel_c mAnmModel;
    dExtAnmTexPat_c mTextureSequence;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    Vector3 mHomePos;

    State *mState;

    daPly_c *mPlayer;
    dActor_c *mLastPlayer;
    s32 mCurrentStateId;
    s16 mLookAngX;
    s16 mLookAngY;
    s16 mMessageId;
    u8 mGaveStar;
    u8 mHoldingBaby;
    u8 mTalkStep;
    u8 mTalkTimer;
    u8  pad_38a[2];

    virtual ~daPgMthr_c() {}
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    daPly_c *FindNewToucher();
    void BeginTalk(daPly_c *who, dActor_c *held);
    void TurnHeadToward(char *b);
    void CheckFollow();
    void UpdateFloorAndWalls(dBgCh_Actr *);
    void UpdateModelAndShadow();
    int StateFollowUpdate();
    int StateFollowEnter();
    int StateTalkUpdate();
    int StateTalkEnter();
    int StateStandUpdate();
    int StateStandEnter();
    void CallStateUpdate();
    void CallStateEnter();
    void ChangeState(int i);
};

typedef char MotherPenguin_size_must_be_0x38c[sizeof(daPgMthr_c) == 0x38c ? 1 : -1];

#endif
