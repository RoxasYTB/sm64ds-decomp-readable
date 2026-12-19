#ifndef DAOBJCTROTATEBLOCK_C_H
#define DAOBJCTROTATEBLOCK_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtRotateBlock_c : dBgActor_c {
    dExtSimpleModel_c mRotatingModel;
    s32 mOffsetY;
    u16 mWaitTimer;
    u8 mState;
    u8 mVariant;
    s16 mTargetAngleZ;
    u8 mUnevenGround;
    u8 mPad37b;
    s32 mFloorY;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;

    virtual ~daObjCtRotateBlock_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateShadow();
    void UpdateClsn();
    void UpdateModel();
};

typedef char
    daObjCtRotateBlock_c_size_must_be_0x3d8[sizeof(daObjCtRotateBlock_c) == 0x3d8 ? 1 : -1];

#endif
