#pragma defer_codegen off

#include "game/actors/platform/rickshaw.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

#define OBJ_KURUMA_CLSN_SCALE 0x199

void daObjKuruma_c_EmitDeletingDestructor(daObjKuruma_c *p) {
    delete p;
}

void daObjKuruma_c_EmitDestructor(daObjKuruma_c *p) {
    p->~daObjKuruma_c();
}

int daObjKuruma_c::CleanupResourcesFrom(Resources *resources) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    resources->model->Release();
    resources->collision->Release();
    return 1;
}

s32 daObjKuruma_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjKuruma_c::Behavior() {
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

int daObjKuruma_c::InitResourcesFrom(Resources *resources) {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*resources->model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*resources->collision), mClsnMat, OBJ_KURUMA_CLSN_SCALE, mAngle.y,
                          *resources->clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    return 1;
}
