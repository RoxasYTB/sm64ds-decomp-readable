#ifndef MASCOT_H
#define MASCOT_H

#include "base_types.h"
#include "engine/model/model_blended.h"
#include "minigame/minigame_mascot_walker.h"

struct Mascot {
    Mascot();
    ~Mascot();

    void Load();
    void Update();
    void Draw();
    void UpdateMatrix();
    void LookAt(int *src);
    void StopLooking();

    ModelFile mModelFile;
    AnimFile mWaitAnimFile;

    dExtBlendAnmModel_c mModel;
    Vector3 mLookTarget;
    Vector3 mPos;
    s16 mRot[3];
    u8 pad_9e[0x4];
    s16 mHeadPitch;
    s16 mHeadYaw;
    u8 pad_a6[0x2];
    s32 mLooking;
};

typedef char Mascot_size_must_be_0xac[sizeof(Mascot) == 0xac ? 1 : -1];

#endif
