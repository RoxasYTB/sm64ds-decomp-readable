//cpp
/**
 * Rainbow Ride flying carpet (ov036 FLYING_CARPET 130).
 *
 * RTTI _ZTI15daObjRcCarpet_c names daObjRcCarpet_c; overlay_actors maps
 * profile 130 to FLYING_CARPET. ov036 is RR. Not buranko / hane /
 * guruguru (siblings in this overlay).
 *
 * Notes:
 * - classInit is `return new daObjRcCarpet_c()`; dPathLiftActor_c's
 *   implicit constructor inlines into it, as in d_a_obj_path_lift.cpp.
 * - Matrix4x3_FromRotationXYZExt has no shared header.
 * - gKokutenModelFile and sObjRcCarpetClps0 CLPS stay outside this TU.
 *   The three ov036 handles are file-scope objects at the bottom of this
 *   file.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_rc_carpet_AssetId {
    ASSET_RC_CARPET_BMD = 0x0697,
    ASSET_RC_CARPET_KCL = 0x0698,
    ASSET_RC_CARPET_WAIT_BCA = 0x0699
};

#include "common.h"
#include "daObjRcCarpet_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "math/Approach.h"
#include "math/MtxStack.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_RC_CARPET_RENDER_WAIT_TIMER_FRAMES_LIMIT 90

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_RC_CARPET_CLSN_SCALE 0x199

struct FlyingCarpetResources {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

typedef char
    FlyingCarpetResources_size_must_be_0x0c[sizeof(FlyingCarpetResources) == 0x0c ? 1 : -1];

extern ModelFile gKokutenModelFile;
extern ModelFile gRcCarpetModelFile;
extern AnimFile gRcCarpetWaitAnimationFile;
extern ClsnFile gRcCarpetCollisionFile;

/* The flying carpet's floor entry. */
extern CLPS_Block sObjRcCarpetClps0;

/* Same single-entry floor block. No ov036 instruction
   relocates to it; the symbol is the retail label. */
extern CLPS_Block sObjRcCarpetClps1;

/* Retail resource-pointer table. */
FlyingCarpetResources sRcCarpetResources = {&gRcCarpetModelFile, &gRcCarpetCollisionFile,
                                             &sObjRcCarpetClps0};

daObjRcCarpet_c *daObjRcCarpet_c_classInit() {
    return new daObjRcCarpet_c();
}

extern "C" SpawnInfo<daObjRcCarpet_c> g_profile_RC_CARPET = {
    daObjRcCarpet_c_classInit,
    0x0082,
    0x0104,
    0x00000002,
    0x00000000,
    0x00300000,
    0x01000000,
    0x00000000,
};

int daObjRcCarpet_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gKokutenModelFile);
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(*sRcCarpetResources.model);
    mAnmModel.SetFile(modelFile, 1, -1);
    dExtFrameCtrl_c::LoadFile(gRcCarpetWaitAnimationFile);
    mAnmModel.SetAnim((BCA_File *)gRcCarpetWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelTransform();
    UpdateClsnPosAndRot();
    KCL_File *collisionFile = dBgW_Kc::LoadFile(*sRcCarpetResources.collision);
    mMeshCollider.SetFile(collisionFile, mClsnMat, OBJ_RC_CARPET_CLSN_SCALE, mAngle.y, *sRcCarpetResources.clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mPathSpeed = FX32_CONST(10);
    mHorzSpeed = mPathSpeed;
    BaseInitResources();
    mPathDirection = 1;
    mRespawnAfterFall = 1;
    return 1;
}

int daObjRcCarpet_c::Behavior() {
    if (mAfterClsnRan)
        ApproachLinear(mRideDipY, -FX32_CONST(20), FX32_CONST(5));
    else
        ApproachLinear(mRideDipY, 0, FX32_CONST(5));
    BaseBehavior();
    mAnmModel.Advance();
    UpdateModelTransform();
    UpdateClsnTransform();
    IsClsnInRange(0, 0);
    return 1;
}

int daObjRcCarpet_c::Render() {
    if (mWaitTimer < OBJ_RC_CARPET_RENDER_WAIT_TIMER_FRAMES_LIMIT && (mWaitTimer & 1))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

int daObjRcCarpet_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gKokutenModelFile.Release();
    sRcCarpetResources.model->Release();
    sRcCarpetResources.collision->Release();
    gRcCarpetWaitAnimationFile.Release();
    return 1;
}

void daObjRcCarpet_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mAnmModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = (mPos.y + mRideDipY) >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

void daObjRcCarpet_c::UpdateClsnTransform() {
    mClsnMat = mAnmModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y + mRideDipY;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

/* Retail construction order; the compiler registers each destructor
 * beside its object. */
ModelFile gRcCarpetModelFile(ASSET_RC_CARPET_BMD);
AnimFile gRcCarpetWaitAnimationFile(ASSET_RC_CARPET_WAIT_BCA);
ClsnFile gRcCarpetCollisionFile(ASSET_RC_CARPET_KCL);

extern "C" {
u32 sRcCarpetBssTail[2];
}
