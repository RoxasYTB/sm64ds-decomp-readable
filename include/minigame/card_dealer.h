#ifndef DEALER_H
#define DEALER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "minigame/minigame_mascot_walker.h"

#define DEALER_HAND_DEAL_END       0
#define DEALER_HAND_LOSE_FIRST     1
#define DEALER_HAND_DEAL_END2      2

struct Dealer {
    typedef void (Dealer::*StateFn)();

    Dealer();
    ~Dealer();

    int Load();
    void Update();
    void Draw();
    void PlayIdle();
    int IsIdle();
    int IsIdleAtRest();
    void StartShuffle(int, short count, s16 *counter);
    void StateShuffle();
    void StartDeal(short count, s16 *counter);
    void StateDeal();
    void StartReveal(int count, s16 *counter);
    void StateReveal();
    int IsBusy();
    int IsAnimDone();
    void StartSwap();
    void StateSwap();
    void PlayLose();
    void StateLose();
    void PlayWin();
    void StateWin();
    void ResetMatrices();
    void StateIdle();

    void (Dealer::*mState)();
    Vector3 mPos;
    s16 mRot[3];
    s16 mHand;

    dExtBlendAnmModel_c mModel;

    dExtSimpleModel_c mTable;
    MascotWalker mWalker;
    s16 *mDealCounter;
    s16 mShuffleLeft;
    s16 mDealDoneAt;
    s16 mShuffleRound;
    s16 mDealLeft;
    s16 mLampTimer;
    s16 mLampPattern;
    s16 mLightAngle;
    s16 mReserved;        

    ModelFile mModelFile;
    ModelFile mTableFile;
    AnimFile mWaitAnim;
    AnimFile mShuffleStartAnim;
    AnimFile mShuffleAnim;
    AnimFile mDealStartAnim;
    AnimFile mDealAnim;
    AnimFile mDealEndAnim;
    AnimFile mDealEnd2Anim;
    AnimFile mDealWaitAnim;
    AnimFile mThrowAnim;
    AnimFile mWinStartAnim;
    AnimFile mWinAnim;
    AnimFile mWinEndAnim;
    AnimFile mLoseAnim;
    void *mModelData;
    void *mTableData;
    s32 mShuffleSoundPlayed;
    s32 mDealSoundPlayed;
};

typedef char Dealer_size_must_be_0x270[sizeof(Dealer) == 0x270 ? 1 : -1];

#endif
