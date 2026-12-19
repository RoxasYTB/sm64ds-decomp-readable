//cpp
/* Production translation unit for ov045/daObjKm2_Nobiru_c.
 * 9 function(s). The stretching platform
 * (registry profile KM2_NOBIRU): it loads the pole-lift model and collision
 * mesh, then grows and shrinks the collider's vertical scale. Render draws
 * the model at that scale.
 *
 * NAME: _ZTS17daObjKm2_Nobiru_c is "17daObjKm2_Nobiru_c";
 * _ZTI reads [__si_class_type_info, that string, _ZTI8dActor_c].
 * The tree previously called the class ExtendingPlatform (coined).
 *
 * The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0
 * then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is
 * ROM-ascending. daObjKm2_Nobiru_c_classInit (historical alias
 * ExtendingPlatform_Spawn, folded in from fold-lane-c-0929) is now the last
 * function in the file, appended after InitResources.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjKm2_Nobiru_c_AssetId { ASSET_KM2_NOBIRU_BMD = 0x0663, ASSET_KM2_NOBIRU_KCL = 0x0664 };

#include "decl_common.h"
#include "daObjKm2_Nobiru_c.h"
#include "SharedFilePtr.h"
#include "math/MtxStack.h"

#define OBJ_KM2_NOBIRU_SCALE_STEP 8 /* fx32 added to or removed from the collider's ScaleY each frame */
#define OBJ_KM2_NOBIRU_EDGE_TOLERANCE_SHIFT 4 /* SetEdgeToleranceShift argument */
#pragma defer_codegen off

extern ClsnFile PoleLift_ClsnFile;
extern ModelFile PoleLift_ModelFile;
extern CLPS_Block sObjKm2NobiruClps;

daObjKm2_Nobiru_c::~daObjKm2_Nobiru_c() {}

void daObjKm2_Nobiru_c::UpdateColliderTransform() {
    Matrix4x3_FromRotationY(&mColliderTransform, mAngle.y);
    mColliderTransform.t.x = mPos.x;
    mColliderTransform.t.y = mPos.y;
    mColliderTransform.t.z = mPos.z;
}

void daObjKm2_Nobiru_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjKm2_Nobiru_c::CleanupResources() {
    mCollider.Disable();
    PoleLift_ModelFile.Release();
    PoleLift_ClsnFile.Release();
    return 1;
}

void daObjKm2_Nobiru_c::OnPendingDestroy() {}

int daObjKm2_Nobiru_c::Render() {
    Vector3 scale;
    scale.x = FX32_ONE;
    /* The scale is read through GetScaleY, because the direct
     * mCollider.scaleY load makes Render differ. */
    scale.y = mCollider.GetScaleY();
    scale.z = FX32_ONE;
    mModel.Render(&scale);
    return 1;
}

int daObjKm2_Nobiru_c::Behavior() {
    /* The scale is read through GetScaleY, because the direct
     * mCollider.scaleY load makes Behavior differ. */
    s32 scaleY = mCollider.GetScaleY();
    if (mGrowing) {
        mCollider.SetScaleY(scaleY + OBJ_KM2_NOBIRU_SCALE_STEP);
        if (mCollider.GetScaleY() > FX32_CONST(1.0))
            mGrowing = 0;
    } else {
        mCollider.SetScaleY(scaleY - OBJ_KM2_NOBIRU_SCALE_STEP);
        if (mCollider.GetScaleY() < FX32_CONST(0.5))
            mGrowing = 1;
    }
    return 1;
}

int daObjKm2_Nobiru_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(PoleLift_ModelFile), 1, -1);
    UpdateModelTransform();
    UpdateColliderTransform();

    /* dBgW_Kc::SetEdgeToleranceShift stays a call because the direct
     * mCollider.edgeToleranceShift = 4 store makes InitResources differ. */
    mCollider.SetFile(dBgW_Kc::LoadFile(PoleLift_ClsnFile), mColliderTransform, FX32_CONST(1.0), mAngle.y,
                      sObjKm2NobiruClps);
    mCollider.SetEdgeToleranceShift(OBJ_KM2_NOBIRU_EDGE_TOLERANCE_SHIFT);
    mCollider.tolerantWallEdges = true;
    mCollider.Enable(this);
    mGrowing = 1;
    return 1;
}

/* Reconstructed source-style name: SM64DS proves daObjKm2_Nobiru_c through
 * RTTI, allocation size, vtable identity, and the KM2_NOBIRU registry
 * profile; later EAD lineage supplies classInit. Exact original spelling is
 * not preserved. Historical alias: ExtendingPlatform_Spawn. */
daObjKm2_Nobiru_c *daObjKm2_Nobiru_c_classInit() {
    return new daObjKm2_Nobiru_c();
}

ModelFile PoleLift_ModelFile(ASSET_KM2_NOBIRU_BMD);
ClsnFile PoleLift_ClsnFile(ASSET_KM2_NOBIRU_KCL);
