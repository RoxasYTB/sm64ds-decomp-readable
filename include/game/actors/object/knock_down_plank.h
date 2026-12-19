#ifndef DAOBJBK_BOTAOSI_C_H
#define DAOBJBK_BOTAOSI_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjBk_Botaosi_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;

    Vector3 mFrontPos;
    s32 mFrontFloorY;
    s32 mOriginalPosY;
    s32 mJumpSpeed;
    s16 mWobbleAng;
    s16 mFallAngVel;
    s16 mWobbleTimer;
    s8 mKnockDir;
    u8 mState;

    u8 pad_398[0x4];

    virtual ~daObjBk_Botaosi_c();

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    void HandleHit(dActor_c *other);
    void UpdateShadow();
    void UpdateModelMatrix();

    virtual void OnAttacked2(dActor_c &other);
    virtual void OnKicked(dActor_c &other);
    virtual void OnHitByMegaChar(daPly_c &player);
};

typedef char daObjBk_Botaosi_c_size_must_be_0x39c[sizeof(daObjBk_Botaosi_c) == 0x39c ? 1 : -1];

#endif
