#ifndef DAOBJCTMECHA09_C_H
#define DAOBJCTMECHA09_C_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha09_c : dBgActor_c {
    u8 pad_31e[0x2];
    s32 mStartPosY;
    s32 mEndPosY;
    s8 mDirection;
    u8 pad_329[0x1];
    u16 mLegTimer;
    u16 mLegLength;
    u8 pad_32e[0x2];
    s32 mGroundY;
    dExtShadowModel_c mShadowModel;

    virtual ~daObjCtMecha09_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void UpdateShadow();

    Matrix4x3 mShadowMat;
};

typedef char daObjCtMecha09_c_size_must_be_0x38c[sizeof(daObjCtMecha09_c) == 0x38c ? 1 : -1];

#endif

#endif
