#ifndef DAOBJDLPYRAMID_C_H
#define DAOBJDLPYRAMID_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct daObjDlPyramid_c : dBgActor_c {
    u8 pad_31e[0x2];

    dExtSimpleModel_c mTopModel;

    Matrix4x3 mClsnMat2;
    Vector3 mHomePos;
    s32 mSpinParticleID;
    s16 mAngVelY;
    u16 mStateTimer;
    u16 mSoundTimer;
    u8 mNumTagsTriggered;
    u8 mState;

    virtual ~daObjDlPyramid_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void FinishDescent();
    void Descend();
    void UpdateClsnMatrix();
    void UpdateModelMatrix();
};

typedef char daObjDlPyramid_c_size_must_be_0x3b8[sizeof(daObjDlPyramid_c) == 0x3b8 ? 1 : -1];

#endif
