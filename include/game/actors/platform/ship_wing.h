#ifndef DAOBJRC_HANE_C_H
#define DAOBJRC_HANE_C_H

#include "engine/model/model_common.h"
#include "game/actor/game_actor.h"

struct daObjRc_Hane_c : dActor_c {
    virtual ~daObjRc_Hane_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelTransform();

    dExtCommonModel_c mModel;
    s16 mBaseAngleX;
    s16 mBaseAngleY;
    s16 mBaseAngleZ;
    u16 mFrame;
    u8 mReverseMotion;
    u8 mPlaySound;
    u8 pad_11a[0x2];
};

typedef char daObjRc_Hane_c_size_must_be_0x11c[sizeof(daObjRc_Hane_c) == 0x11c ? 1 : -1];

#endif
