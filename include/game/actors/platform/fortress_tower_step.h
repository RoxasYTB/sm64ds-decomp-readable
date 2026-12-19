#ifndef DAOBJBK_LIFT_C_H
#define DAOBJBK_LIFT_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjBk_Lift_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;
    s32 mFloorPosY;
    s32 mMinPosY;
    s32 mMaxPosY;
    s32 mShadowOffsetX;
    s32 mShadowOffsetY;
    s32 mSoundID;
    u8 mMoveTimer;
    u8 mJustSteppedOn;
    u8 mMove;

    virtual ~daObjBk_Lift_c() {}

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();
    void UpdateShadow();
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    void OnStoodOn(dActor_c *);
    virtual void OnHitByMegaChar(daPly_c &player);

    virtual void Kill();
};

typedef char daObjBk_Lift_c_size_must_be_0x394[sizeof(daObjBk_Lift_c) == 0x394 ? 1 : -1];

#endif
