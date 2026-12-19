#ifndef DAOBJCTMECHA11_C_H
#define DAOBJCTMECHA11_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha11_c : dBgActor_c {
    s8 mRandDirection;
    u8 pad_31f;
    u16 mRandTimer;
    u16 mRandFrames;
    s32 mFloorPosY;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;

    virtual ~daObjCtMecha11_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateShadow();
    void UpdateModel();
};

typedef char daObjCtMecha11_c_size_must_be_0x380[sizeof(daObjCtMecha11_c) == 0x380 ? 1 : -1];

#endif
