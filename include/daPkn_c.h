#ifndef DAPKN_C_H
#define DAPKN_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dExtSimpleModel_c.h"
#include "dCcAc_c.h"
#include "dCcAcPos_c.h"
#include "dBgCh_Actr.h"

struct daPkn_c : dEnemyBase_c {
    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModel;
    dBgCh_Actr      mWithMeshClsn;
    dCcAc_c         mdCcAc_c1;
    dCcAc_c         mdCcAc_c2;
    dCcAcPos_c      mdCcAcPos_c;
    Vector3 mBubbleScale;
    Vector3         mBubblePos;
    Vector3         mHeadClsnOffset;
    Vector3         mHomePos;
    s32             mState;
    u8              mClsnEnabled;
    u8              mSubSoundFadedOut;
    u8              pad_45e[0x2];
    daPly_c *mClosestPlayer;
    s32             mPlayerDist;
    s16             mTargetAngleY;
    u8              pad_46a[0x2];
    s32 mPlayerAirborne;
    s32             mParticleHandle;
    s32             mParticleHandle2;
    s32             mLoopSoundHandle;

    virtual ~daPkn_c() {}

    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void StateWait();
    void StateSleep();
    void StateBite();
    void StateWake();
    void StateDoze();
    void StateDie();
    void StateShrink();
    void StateGone();
    void StateRegrow();

    void Die();
    void EnterLunge(int frame);
    void UpdatePose();
    int  CheckHits();
    int  PlayerMovingFast();
    void TrackClosestPlayer();
};

typedef char daPkn_c_size_must_be_0x47c[sizeof(daPkn_c) == 0x47c ? 1 : -1];

#endif
