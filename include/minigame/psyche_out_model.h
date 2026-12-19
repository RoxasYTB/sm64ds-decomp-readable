#ifndef DMG3DESPMODEL_C_H
#define DMG3DESPMODEL_C_H

#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "minigame/psyche_out_anim_set.h"

struct dMg3DEspModel_c {
    typedef void (dMg3DEspModel_c::*State)();

    dMg3DEspModel_c();
    ~dMg3DEspModel_c();

    void ResetTransform();
    void Render();
    void Behavior();
    void Reset();
    int InitResources();

    void Idle();
    void Hit();
    void StartHit();
    void Intro();
    void StartIntro();
    void Wait();
    void StartWait();

    s32 mUnusedPosX;
    s32 mUnusedPosY;
    s32 mUnusedPosZ;
    dExtAnmModel_c mAnmModel;
    dExtAnmTexPat_c mTextureSequence;
    dMg3DEspAnimSet_c mAnimSet;
    u32 mParticleSys;
    s32 mShowSparks;
    s32 mMuted;
    State mState;
    s16 mTextureFrame;
    u8 mPolygonID;
    u8 pad_21b;
};

typedef char dMg3DEspModel_c_size_must_be_0x21c[
    sizeof(dMg3DEspModel_c) == 0x21c ? 1 : -1];

#endif
