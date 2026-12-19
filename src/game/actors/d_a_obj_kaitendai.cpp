#pragma defer_codegen off

#include "daObjKaitendai_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"

#include "ResourceDescriptor.h"

#define OBJ_KAITENDAI_CLSN_SCALE 0x199

void daObjKaitendai_c_EmitDeletingDestructor(daObjKaitendai_c *p) {
    delete p;
}

void daObjKaitendai_c_EmitDestructor(daObjKaitendai_c *p) {
    p->~daObjKaitendai_c();
}

int daObjKaitendai_c::CleanupResourcesFrom(ResourceDescriptor *descriptor) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    descriptor->model->Release();
    descriptor->collision->Release();
    return 1;
}

s32 daObjKaitendai_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjKaitendai_c::Behavior() {
    mPrevAngle.y += mPrevAngle.z;
    mAngle.y = mPrevAngle.y;
    UpdateModelPosAndRotY();
    if (IsClsnInRangeOnScreen(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

int daObjKaitendai_c::InitResourcesFrom(ResourceDescriptor *descriptor, s16 angle) {
    s16 y;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*descriptor->model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*descriptor->collision), mClsnMat, OBJ_KAITENDAI_CLSN_SCALE, mAngle.y,
                          *descriptor->clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mPrevAngle.z = angle;
    y = mAngle.z;
    if (y != 0) {
        mPrevAngle.z = y;
        mAngle.z = 0;
    }
    return 1;
}
