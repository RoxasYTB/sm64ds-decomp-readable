#ifndef DADSNBASE_C_H
#define DADSNBASE_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"

struct SharedFilePtr;
struct CLPS_Block;

struct DsnBaseFileTable {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
    SharedFilePtr *texAnim;
    int shadowExtentX;
    int shadowExtentZ;
};

typedef char DsnBaseFileTable_size_must_be_0x18[sizeof(DsnBaseFileTable) == 0x18 ? 1 : -1];

struct daDsnBase_c : dBgActor_c {
    DsnBaseFileTable *mFileTable;
    dExtAnmTexPat_c mTextureSequence;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMtx;
    s32 mRiseY;
    s32 mGroundY;
    s32 mState;
    s16 mTurnTargetAngle;
    u8 mTimer;
    u8 mLandCount;

    virtual ~daDsnBase_c() {}

    virtual s32 InitResources() = 0;
    virtual s32 Behavior() = 0;

    virtual s32 CleanupResources();
    virtual s32 Render();

    s32 Init();

    void StateRise();
    void StateHover();
    void StateSlam();
    void StateRest();
    void StateRecover();
    void UpdateDropShadow();
    int WakeNearYoshiEgg();
};

typedef char daDsnBase_c_size_must_be_0x3a0[sizeof(daDsnBase_c) == 0x3a0 ? 1 : -1];

#endif

#endif
