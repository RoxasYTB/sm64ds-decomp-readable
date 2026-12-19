#ifndef DAOBJWC_MIZU_C_H
#define DAOBJWC_MIZU_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjWc_Mizu_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtAnmTexSRT_c mTextureTransformer;
    s32 mTargetPosY;
    u8 mUseSpawnPosY;
    u8 pad_339[0x3];
    s32 mSoundID;
    s8 mTrueAreaID;
    u8 pad_341;

    s16 mPhaseAngle;
    s32 mWaterHeight;

    virtual ~daObjWc_Mizu_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateClsnTransform();
    void UpdateModelTransform();
};

typedef char daObjWc_Mizu_c_size_must_be_0x348[sizeof(daObjWc_Mizu_c) == 0x348 ? 1 : -1];

#endif

#endif
