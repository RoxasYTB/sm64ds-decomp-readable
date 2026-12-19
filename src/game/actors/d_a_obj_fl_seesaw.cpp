//cpp
/* Lethal Lava Land's seesaw platform (registry profile FL_SEESAW), a
 * dBgActor_c leaf. While mSwingCooldown is zero Behavior adds mSwingStep
 * to mAngle.x every frame; once the tilt passes +-0x400 the step's sign
 * flips and the cooldown reloads to 0x1e.
 *
 * _ZTS16daObjFl_Seesaw_c is "16daObjFl_Seesaw_c" and
 * _ZTI names dBgActor_c. The out-of-line destructor is the key function,
 * so this TU emits _ZTV/_ZTI/_ZTS; `#pragma defer_codegen off` lays .text
 * down in source order, so the file is ROM-ascending and the registry
 * factory daObjFl_Seesaw_c_classInit comes last. Do not reorder.
 *
 * Notes:
 * - gFlShisoModelFile (the seesaw BMD), gFlShisoCollisionFile (the KCL)
 *   and sFlShisoClpsBlock (the CLPS row SetFile is handed) are data rows
 *   outside this TU.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjFl_Seesaw_c_AssetId { ASSET_FL_SHISO_BMD = 0x0610, ASSET_FL_SHISO_KCL = 0x0611 };

#include "math/Matrix.h"
#include "daObjFl_Seesaw_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "SpawnInfo.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_FL_SEESAW_BEHAVIOR_SWING_COOLDOWN_FRAMES 30
#define OBJ_FL_SEESAW_SWING_STEP 0x10 /* initial angle step (negative: one way) of the swing, angle units */

/* File-scope objects at the end of this file construct the two resource
 * handles (model file 0x610, collision file 0x611). mwcc emits
 * __sinit_d_a_obj_fl_seesaw.cpp from those definitions. */
extern ModelFile gFlShisoModelFile;
extern ClsnFile gFlShisoCollisionFile;
extern CLPS_Block sFlShisoClpsBlock;

#pragma defer_codegen off

/* Vtable slots 16 (D1) and 17 (D0). */
daObjFl_Seesaw_c::~daObjFl_Seesaw_c() {}

/* Writes mModel's transform from mPos.x/.y/.z and mAngle.x/.y/.z -- the base's
 * UpdateModelPosAndRotY job, on three axes. */
void daObjFl_Seesaw_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

s32 daObjFl_Seesaw_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gFlShisoModelFile.Release();
    gFlShisoCollisionFile.Release();
    return 1;
}

s32 daObjFl_Seesaw_c::Render() {
    mModel.Render(0);
    return 1;
}

/* Slot 6. */
s32 daObjFl_Seesaw_c::Behavior() {
    mMeshCollider.SetClipRadius(FX32_CONST(1616));
    if (DecIfAbove0_Byte(&mSwingCooldown) == 0) {
        mAngle.x += mSwingStep;
        if (mAngle.x >= DEG(5.625) || mAngle.x <= -DEG(5.625)) {
            mSwingStep = -mSwingStep;
            mSwingCooldown = OBJ_FL_SEESAW_BEHAVIOR_SWING_COOLDOWN_FRAMES;
        }
    }
    UpdateModelTransform();
    if (IsClsnInRange(0, 0) != 0) {
        UpdateClsnPosAndRot();
    }
    return 1;
}

/* Slot 0. */
s32 daObjFl_Seesaw_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gFlShisoModelFile), 1, -1);
    UpdateModelTransform();
    UpdateClsnPosAndRot();
    KCL_File *kcl = dBgW_Kc::LoadFile(gFlShisoCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sFlShisoClpsBlock);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mSwingStep = -OBJ_FL_SEESAW_SWING_STEP;
    return 1;
}

daObjFl_Seesaw_c *daObjFl_Seesaw_c_classInit() {
    return new daObjFl_Seesaw_c();
}

/* Static-init globals (was the handwritten __sinit_ov022_02112e58 shard).
 * Definition order is the retail initializer's construction order: the
 * model handle (file 0x610), then the collision handle (file 0x611). */
ModelFile gFlShisoModelFile(ASSET_FL_SHISO_BMD);
ClsnFile gFlShisoCollisionFile(ASSET_FL_SHISO_KCL);

extern "C" SpawnInfo<daObjFl_Seesaw_c> g_profile_FL_SEESAW = {daObjFl_Seesaw_c_classInit,
                                                              77,
                                                              285,
                                                              0x00000002,
                                                              0x00000000,
                                                              0x00650000,
                                                              0x02000000,
                                                              0x00000000};
