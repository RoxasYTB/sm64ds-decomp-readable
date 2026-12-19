#ifndef DASNMBTH_C_H
#define DASNMBTH_C_H

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_position.h"
#include "engine/math/matrix_types.h"

struct daPly_c;

struct SnowmanBreathParticle {
    dCcPos_c mCollider;
    u32 mParticleID;
    Vector3 mPos;
    u8 mPad4c[0xc];
    s16 mAngleX;
    s16 mAngleY;
    s16 mAngleZ;
    u8 mTimer;
    u8 mPad5f;

    SnowmanBreathParticle();
    ~SnowmanBreathParticle();

    void HitPlayer();
    void CheckSnowman();
    void UpdatePosition();
    void Render();
    void Behavior();
    int TrySpawn(daPly_c &player);
};

typedef char SnowmanBreathParticle_size_must_be_0x60[
    sizeof(SnowmanBreathParticle) == 0x60 ? 1 : -1];

struct daSnmBth_c : dActor_c {
    static const int PARTICLE_NUM = 50;
    SnowmanBreathParticle mParticles[PARTICLE_NUM];
    Matrix4x3 mInvModelMat;
    daPly_c *mTalkPlayer;
    s32 mTalkTimer;
    u32 mSoundHandle;
    u8 mTalkDone;
    u8 mPad13d1;
    u8 mTalkState;
    u8 mNextParticle;

    virtual ~daSnmBth_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    int IsPlayerInRange();
};

typedef char SnowmanBreath_size_must_be_0x13d4[
    sizeof(daSnmBth_c) == 0x13d4 ? 1 : -1];

#endif
