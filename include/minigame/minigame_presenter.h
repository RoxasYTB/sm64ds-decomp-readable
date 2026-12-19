#ifndef PRESENTER_H
#define PRESENTER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"

struct Presenter {
    typedef void (Presenter::*StateFn)();

    Presenter();
    ~Presenter();

    int Load();
    void TrackStylus();
    void Update();
    void Draw();
    int IsIdle();
    int IsAnimDone();
    void ResetPose();
    void PlayIdle();
    void StateIdle();
    void PlayMatch();
    void StateWin();
    void PlayMiss();
    void StateMistake();
    void PlayCheer();
    void StateSurprisedThenSmile();
    void PlayLose();
    void StateLoseStart();
    void PlayCheerLoop();
    void StateSurprisedThenIdle();
    void UpdateMatrix();

    void (Presenter::*mState)();

    dExtBlendAnmModel_c mFace;
    dExtSimpleModel_c mBack;
    dExtAnmTexPat_c mTexSeq;
    dExtAnmTexSRT_c mTexAnim;
    ModelFile mFaceModel;
    ModelFile mBackModel;
    AnimFile mWaitAnim;
    AnimFile mMistakeAnim;
    AnimFile mWinAnim;
    AnimFile mLoseAnim;
    AnimFile mLoseStartAnim;
    AnimFile mLoseEndAnim;
    AnimFile mSmileAnim;
    AnimFile mSurprisedAnim;
    TexSeqFile mWaitTexSeq;
    TexSeqFile mMistakeTexSeq;
    TexSeqFile mWinTexSeq;
    TexSeqFile mLoseTexSeq;
    TexSeqFile mLoseStartTexSeq;
    TexSeqFile mLoseEndTexSeq;
    TexSeqFile mSmileTexSeq;
    TexSeqFile mSurprisedTexSeq;
    Vector3 mPos;
    s32 mSway[4];

    s32 mTouchX;
    s32 mTouchY;
    s32 mTouchLocked;
    s32 mQuiet;
};

typedef char Presenter_size_must_be_0x1ac[sizeof(Presenter) == 0x1ac ? 1 : -1];

#endif
