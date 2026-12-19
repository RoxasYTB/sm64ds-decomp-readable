#ifndef MASCOTWALKER_H
#define MASCOTWALKER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_shadow.h"

struct WalkPath;

struct MascotWalker {
    typedef void (MascotWalker::*StateFn)();

    MascotWalker();
    ~MascotWalker();

    void Load();
    void Update();
    void Draw();
    void UpdateMatrix();
    void StartNextPath();
    void StateWalk();
    void StartPause();
    void StatePause();

    ModelFile mModelFile;
    AnimFile mPauseAnimFile;
    AnimFile mWalkAnimFile;

    dExtBlendAnmModel_c mModel;
    dExtShadowModel_c mShadow;
    WalkPath *mPath;
    void (MascotWalker::*mState)();

    Vector3 mScale;
    Vector3 mPos;
    Vector3 mDir;
    s32 mPathPoint;
    s32 mPathIndex;
    s16 mAngleX;
    s16 mAngleY;
    s16 mAngleZ;
    s16 mTargetAngle;

    s16 mHeadAngle;

    s16 mStateTimer;
    s32 mPaused;
};

typedef char MascotWalker_size_must_be_0xf8[sizeof(MascotWalker) == 0xf8 ? 1 : -1];

#endif
