#ifndef FLOWERFACE_H
#define FLOWERFACE_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_animated.h"

struct FallingPetal {
    FallingPetal();
    ~FallingPetal();

    void SetModel(BMD_File *model);
    void Spawn(const VecFx32 *pos, const VecFx32 *vel);
    void Update();
    void Draw();
    void UpdateMatrix();

    Vector3 mPos;
    Vector3 mVel;
    Vector3 mAccel;
    Vector3 mAxis;
    s32 mRot[4];
    s32 mActive;
    dExtSimpleModel_c mModel;
    s16 mLife;
    u8 pad_96[0x2];
};

struct FlowerFace {
    typedef void (FlowerFace::*StateFn)();

    FlowerFace();
    ~FlowerFace();

    int Load();
    void Update();
    void Draw();
    void Reset();
    int IsIdle();
    void PlayIdle();
    void PlayPetalPulled();
    void StatePick();
    void PlayLike();
    void PlayHate();
    void StateIdle();
    void StateLike();
    void StateHate();

    void (FlowerFace::*mState)();
    static const int PETAL_NUM = 22;
    FallingPetal mPetals[PETAL_NUM];

    dExtAnmModel_c mModel;
    ModelFile mModelFile;
    ModelFile mPetalFile;
    AnimFile mWaitAnim;

    AnimFile mPickAnim;
    AnimFile mLikeAnim;
    AnimFile mHateAnim;
};

typedef char FallingPetal_size_must_be_0x98[sizeof(FallingPetal) == 0x98 ? 1 : -1];
typedef char FlowerFace_size_must_be_0xdac[sizeof(FlowerFace) == 0xdac ? 1 : -1];

#endif
